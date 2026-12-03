// demo_sensors.cpp - SR602 PIR, analog rain sensor, analog LDR and a DHT11.
// Readings page across the 1602 LCD in a slow rotation; the LCD itself is
// owned by demo_lcd, this module only draws through its public API. Under
// -DDEBUG the same readings also go out on the UART once a second.

#include <main.h>

typedef struct {
    float temperature_c;
    float humidity_pct;
    uint16_t light_raw;
    uint16_t rain_raw;
    bool motion;
    uint32_t motion_events;
    uint32_t last_analog_ms;
    uint32_t last_dht_ms;
    uint32_t last_page_ms;
    uint32_t last_report_ms;
    uint8_t page;
    bool dirty;
} sensorState_t;

static const uint16_t ADC_FULL_SCALE = 4095;

static const uint32_t SENSOR_ANALOG_MS = 250;
static const uint32_t SENSOR_DHT_MS = 2500;
static const uint32_t SENSOR_PAGE_MS = 3000;
static const uint32_t SENSOR_REPORT_MS = 1000;
static const uint8_t SENSOR_PAGE_COUNT = 3;

// Cheap rain boards pull the analog output low as water bridges the pads.
// If yours climbs instead, make this false.
static const bool RAIN_WET_IS_LOW = true;

static const uint8_t RAIN_DAMP_PERCENT = 20;
static const uint8_t RAIN_WET_PERCENT = 55;

static DHT dht(DHT_PIN, DHT11);
static sensorState_t sensor_state;

static uint8_t demo_sensors_percent(const uint16_t raw) {
    return (uint8_t)(((uint32_t)raw * 100U) / ADC_FULL_SCALE);
}

static uint8_t demo_sensors_rain_wetness(const uint16_t raw) {
    const uint8_t level = demo_sensors_percent(raw);

    return RAIN_WET_IS_LOW ? (uint8_t)(100U - level) : level;
}

static const char *demo_sensors_rain_label(const uint8_t wetness) {
    if (wetness >= RAIN_WET_PERCENT) {
        return "WET";
    }
    if (wetness >= RAIN_DAMP_PERCENT) {
        return "DAMP";
    }
    return "DRY";
}

// snprintf with %f is not portable across cores, so fixed-point by hand.
static void demo_sensors_put_fixed(char *buffer, size_t size, const char *label,
                                   const float value, const char *unit) {
    int32_t tenths;
    bool negative;

    if (isnan(value)) {
        snprintf(buffer, size, "%s --.- %s", label, unit);
        return;
    }

    negative = (value < 0.0f);
    tenths = (int32_t)(fabsf(value) * 10.0f + 0.5f);
    snprintf(buffer, size, "%s %s%ld.%ld %s", label, negative ? "-" : "",
             (long)(tenths / 10), (long)(tenths % 10), unit);
}

static void demo_sensors_render(const uint8_t page) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    switch (page) {
    case 0:
        demo_sensors_put_fixed(top, sizeof(top), "TEMP", sensor_state.temperature_c, "C");
        demo_sensors_put_fixed(bottom, sizeof(bottom), "HUM", sensor_state.humidity_pct, "%");
        break;
    case 1: {
        const uint8_t wetness = demo_sensors_rain_wetness(sensor_state.rain_raw);

        snprintf(top, sizeof(top), "LIGHT %u %%",
                 (unsigned)demo_sensors_percent(sensor_state.light_raw));
        snprintf(bottom, sizeof(bottom), "RAIN %s %u%%",
                 demo_sensors_rain_label(wetness), (unsigned)wetness);
        break;
    }
    default:
        snprintf(top, sizeof(top), "PIR %s", sensor_state.motion ? "MOTION" : "CLEAR");
        snprintf(bottom, sizeof(bottom), "EVENTS %lu",
                 (unsigned long)sensor_state.motion_events);
        break;
    }

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

#ifdef DEBUG
// Every reading at once, one line per report: the LCD pages through them one
// pair at a time, so a console capture is the cheap way to tune the rain
// thresholds without watching the screen.
static void demo_sensors_report(void) {
    char temperature[DEMO_LCD_COLUMNS + 1];
    char humidity[DEMO_LCD_COLUMNS + 1];
    const uint8_t wetness = demo_sensors_rain_wetness(sensor_state.rain_raw);

    demo_sensors_put_fixed(temperature, sizeof(temperature), "T",
                           sensor_state.temperature_c, "C");
    demo_sensors_put_fixed(humidity, sizeof(humidity), "H",
                           sensor_state.humidity_pct, "%");
    debug_serial_printf(
        "[SENSOR] %s %s light=%u%% rain=%s(%u%%) pir=%s events=%lu\n",
        temperature, humidity, (unsigned)demo_sensors_percent(sensor_state.light_raw),
        demo_sensors_rain_label(wetness), (unsigned)wetness,
        sensor_state.motion ? "MOTION" : "CLEAR",
        (unsigned long)sensor_state.motion_events);
}

static void demo_sensors_report_due(const uint32_t now) {
    if ((now - sensor_state.last_report_ms) < SENSOR_REPORT_MS) {
        return;
    }
    sensor_state.last_report_ms = now;

    demo_sensors_report();
}
#endif

static void demo_sensors_sample(const uint32_t now) {
    if ((now - sensor_state.last_analog_ms) >= SENSOR_ANALOG_MS) {
        const bool motion = (digitalRead(PIR_PIN) == HIGH);

        sensor_state.last_analog_ms = now;
        sensor_state.light_raw = (uint16_t)analogRead(LDR_PIN);
        sensor_state.rain_raw = (uint16_t)analogRead(RAIN_PIN);
        if (motion && !sensor_state.motion) {
            sensor_state.motion_events++;
        }
        sensor_state.motion = motion;
        sensor_state.dirty = true;
    }

    if ((now - sensor_state.last_dht_ms) >= SENSOR_DHT_MS) {
        const float temperature_c = dht.readTemperature();
        const float humidity_pct = dht.readHumidity();

        sensor_state.last_dht_ms = now;
        if (!isnan(temperature_c) && !isnan(humidity_pct)) {
            sensor_state.temperature_c = temperature_c;
            sensor_state.humidity_pct = humidity_pct;
        }
        sensor_state.dirty = true;
    }

    if ((now - sensor_state.last_page_ms) >= SENSOR_PAGE_MS) {
        sensor_state.last_page_ms = now;
        sensor_state.page = (uint8_t)((sensor_state.page + 1) % SENSOR_PAGE_COUNT);
        sensor_state.dirty = true;
    }
}

void demo_sensors_setup(void) {
    pinMode(PIR_PIN, INPUT);
    dht.begin();

    sensor_state = sensorState_t{};
    sensor_state.temperature_c = NAN;  // renders as --.- until the first read
    sensor_state.humidity_pct = NAN;
    sensor_state.last_analog_ms = millis();
    sensor_state.last_dht_ms = sensor_state.last_analog_ms;
    sensor_state.last_page_ms = sensor_state.last_analog_ms;
    sensor_state.last_report_ms = sensor_state.last_analog_ms;
    sensor_state.dirty = true;
}

void demo_sensors_loop(void) {
    const uint32_t now = millis();

    demo_sensors_sample(now);
#ifdef DEBUG
    demo_sensors_report_due(now);
#endif
    if (!sensor_state.dirty) {
        return;
    }
    sensor_state.dirty = false;
    demo_sensors_render(sensor_state.page);
}
