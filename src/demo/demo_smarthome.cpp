// demo_smarthome.cpp - the house on one board. Sensors run on their own timers,
// actuators follow the automatic rules unless a manual mode holds them, and
// the LCD pages through the readings. Tuning matches the single-sensor demos.
#include <main.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_PN532.h>
#include <ESP32Servo.h>
#include <string.h>

// Tags that open the door, as the uppercase hex UID the LCD shows.
static const char *const ALLOWED_UIDS[] = {
    "79151CE6",
};
static const size_t ALLOWED_UID_COUNT = sizeof(ALLOWED_UIDS) / sizeof(ALLOWED_UIDS[0]);

// IRQ and RESET are not used over I2C. Any free GPIO will do.
static const uint8_t PN532_IRQ_PIN = 16;
static const uint8_t PN532_RESET_PIN = 17;
static const uint32_t NFC_POLL_TIMEOUT_MS = 50;

static const int DOOR_CLOSED_DEG = 95;
static const int DOOR_OPEN_DEG = 170;
static const uint32_t DOOR_OPEN_MS = 3000;
static const uint32_t DENY_MS = 1500;

static const int CLOTHES_OUT_DEG = 82;
static const int CLOTHES_IN_DEG = 5;
static const bool RAIN_WET_IS_LOW = true;
static const uint8_t RAIN_WET_PERCENT = 55;  // at or above: clothes go in
static const uint8_t RAIN_DRY_PERCENT = 20;  // at or below: clothes come out

static const bool LDR_BRIGHT_IS_HIGH = false;  // same wiring as demo_ldr.cpp
static const uint8_t LDR_DARK_ON_PCT = 40;
static const uint16_t ADC_FULL_SCALE = 4095;

static const uint8_t LED_COUNT = 4;  // WS2812B LEDs in the 2x2 matrix
static const uint8_t LED_MAX_BRIGHTNESS = 80;     // status colours and full ambient
static const uint8_t LED_MOTION_BRIGHTNESS = 40;  // idle floor while motion is seen

static const uint32_t DHT_READ_MS = 2000;
static const uint32_t SENSOR_MS = 250;
static const uint32_t LCD_MS = 250;
static const uint32_t PAGE_MS = 3000;

static DHT dht(DHT_PIN, DHT11);
static Adafruit_PN532 nfc(PN532_IRQ_PIN, PN532_RESET_PIN, &Wire);
static Adafruit_NeoPixel leds(LED_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);
static Servo door;
static Servo clothes;

static smarthomeState_t state;
static bool nfc_ready;
static bool denied_latched;
static uint32_t denied_since_ms;
static uint32_t door_open_since_ms;
static uint32_t dht_last_ms;
static uint32_t sensor_last_ms;
static uint32_t lcd_last_ms;
static uint32_t page_last_ms;
static uint8_t page;

static uint8_t adc_to_pct(const uint16_t raw) {
    return (uint8_t)(((uint32_t)raw * 100U) / ADC_FULL_SCALE);
}

static bool denied_active(const uint32_t now) {
    return denied_latched && ((now - denied_since_ms) < DENY_MS);
}

static void door_set(const bool open) {
    state.door_open = open;
    door.write(open ? DOOR_OPEN_DEG : DOOR_CLOSED_DEG);
}

static void clothes_set(const bool inside) {
    state.clothes_inside = inside;
    clothes.write(inside ? CLOTHES_IN_DEG : CLOTHES_OUT_DEG);
}

static void uid_to_text(const uint8_t *uid, const uint8_t length) {
    size_t used = 0;

    state.last_uid[0] = '\0';
    for (uint8_t i = 0; i < length && i < 7; i++) {
        used += (size_t)snprintf(state.last_uid + used, sizeof(state.last_uid) - used,
                                 "%02X", uid[i]);
    }
}

static bool uid_is_allowed(void) {
    for (size_t i = 0; i < ALLOWED_UID_COUNT; i++) {
        if (strcmp(state.last_uid, ALLOWED_UIDS[i]) == 0) {
            return true;
        }
    }
    return false;
}

static void read_tag(const uint32_t now) {
    uint8_t uid[7];
    uint8_t uid_length = 0;

    if (!nfc_ready ||
        !nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uid_length, NFC_POLL_TIMEOUT_MS)) {
        return;
    }
    uid_to_text(uid, uid_length);
    state.has_card = true;

    if (uid_is_allowed()) {
        denied_latched = false;
        if (state.door_mode == DOOR_AUTO) {
            if (!state.door_open) {
                door_set(true);
                demo_buzzer_beep(100);  // accepted chirp
            }
            door_open_since_ms = now;  // holding a valid tag keeps it open
        }
    } else if (!state.door_open) {
        if (!denied_active(now)) {
            demo_buzzer_beep(400);  // invalid tag: long beep on a new denial
        }
        denied_latched = true;
        denied_since_ms = now;
    }
}

static void door_timer(const uint32_t now) {
    if (state.door_mode == DOOR_AUTO && state.door_open &&
        ((now - door_open_since_ms) >= DOOR_OPEN_MS)) {
        door_set(false);
    }
}

static const char *rain_label(const uint8_t wetness) {
    if (wetness >= RAIN_WET_PERCENT) {
        return "WET";
    }
    if (wetness <= RAIN_DRY_PERCENT) {
        return "DRY";
    }
    return "DAMP";
}

static void read_light_and_rain(void) {
    const uint8_t light = adc_to_pct((uint16_t)analogRead(LDR_PIN));
    const uint8_t rain = adc_to_pct((uint16_t)analogRead(RAIN_PIN));

    state.light_pct = LDR_BRIGHT_IS_HIGH ? light : (uint8_t)(100 - light);
    state.wetness_pct = RAIN_WET_IS_LOW ? (uint8_t)(100 - rain) : rain;

    if (state.clothes_mode != CLOTHES_AUTO) {
        return;
    }
    if (!state.clothes_inside && (state.wetness_pct >= RAIN_WET_PERCENT)) {
        clothes_set(true);
        demo_buzzer_beep(200);  // rain: clothes going in
    } else if (state.clothes_inside && (state.wetness_pct <= RAIN_DRY_PERCENT)) {
        clothes_set(false);
    }
}

static void read_dht(void) {
    const float temperature = dht.readTemperature();
    const float humidity = dht.readHumidity();

    if (!isnan(temperature) && !isnan(humidity)) {
        state.temperature_c = temperature;
        state.humidity_pct = humidity;
    }
}

static void read_motion(void) {
    const bool detected = (digitalRead(PIR_PIN) == HIGH);

    if (detected && !state.motion) {
        state.motion_events++;
    }
    state.motion = detected;
}

static uint8_t ambient_brightness(void) {
    const uint8_t darkness = (uint8_t)(100 - state.light_pct);

    if (darkness < LDR_DARK_ON_PCT) {
        return 0;
    }
    return (uint8_t)map(darkness, LDR_DARK_ON_PCT, 100, 0, LED_MAX_BRIGHTNESS);
}

// Status colours win over the idle light: red for a denied tag, green while
// the door is open, white otherwise.
static void update_leds(void) {
    uint8_t brightness = 0;
    uint32_t color = leds.Color(255, 255, 255);

    if (state.denied) {
        color = leds.Color(255, 0, 0);
        brightness = LED_MAX_BRIGHTNESS;
    } else if (state.door_open) {
        color = leds.Color(0, 255, 0);
        brightness = LED_MAX_BRIGHTNESS;
    } else if (state.led_mode == LEDS_AUTO) {
        brightness = ambient_brightness();
        if (state.motion && (brightness < LED_MOTION_BRIGHTNESS)) {
            brightness = LED_MOTION_BRIGHTNESS;
        }
    }

    leds.setBrightness(brightness);
    leds.fill(color);
    leds.show();
    state.led_pct = (uint8_t)(((uint32_t)brightness * 100U) / 255U);
}

static void draw(void) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];
    const uint8_t pages = (state.ip[0] != '\0') ? 6 : 5;

    if (state.denied) {
        snprintf(top, sizeof(top), "INVALID TAG");
        snprintf(bottom, sizeof(bottom), "%s", state.last_uid);
    } else {
        switch (page % pages) {
        case 0:
            if (isnan(state.temperature_c)) {
                snprintf(top, sizeof(top), "TEMP --C");
            } else {
                snprintf(top, sizeof(top), "TEMP %dC", (int)(state.temperature_c + 0.5f));
            }
            if (isnan(state.humidity_pct)) {
                snprintf(bottom, sizeof(bottom), "HUM --%%");
            } else {
                snprintf(bottom, sizeof(bottom), "HUM %d%%", (int)(state.humidity_pct + 0.5f));
            }
            break;
        case 1:
            snprintf(top, sizeof(top), "LIGHT %u%%", (unsigned)state.light_pct);
            snprintf(bottom, sizeof(bottom), "LEDS  %u%%", (unsigned)state.led_pct);
            break;
        case 2:
            snprintf(top, sizeof(top), "RAIN %s %u%%", rain_label(state.wetness_pct),
                     (unsigned)state.wetness_pct);
            snprintf(bottom, sizeof(bottom), "CLOTHES %s",
                     state.clothes_inside ? "IN" : "OUT");
            break;
        case 3:
            snprintf(top, sizeof(top), "DOOR %s", state.door_open ? "OPEN" : "CLOSED");
            snprintf(bottom, sizeof(bottom), "%s",
                     state.has_card ? state.last_uid : "TAP A TAG");
            break;
        case 4:
            snprintf(top, sizeof(top), "PIR %s", state.motion ? "MOTION" : "CLEAR");
            snprintf(bottom, sizeof(bottom), "EVENTS %lu",
                     (unsigned long)state.motion_events);
            break;
        default:
            snprintf(top, sizeof(top), "NET");
            snprintf(bottom, sizeof(bottom), "%s", state.ip);
            break;
        }
    }

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_smarthome_set_door_mode(const doorMode_t mode) {
    state.door_mode = mode;
    door_set(mode == DOOR_FORCE_OPEN);
}

void demo_smarthome_set_clothes_mode(const clothesMode_t mode) {
    state.clothes_mode = mode;
    if (mode == CLOTHES_FORCE_IN) {
        clothes_set(true);
    } else if (mode == CLOTHES_FORCE_OUT) {
        clothes_set(false);
    }
}

void demo_smarthome_set_led_mode(const ledMode_t mode) {
    state.led_mode = mode;
}

void demo_smarthome_set_ip(const char *ip) {
    snprintf(state.ip, sizeof(state.ip), "%s", (ip != NULL) ? ip : "");
}

const smarthomeState_t *demo_smarthome_state(void) {
    return &state;
}

void demo_smarthome_setup(void) {
    state = smarthomeState_t{};
    state.temperature_c = NAN;
    state.humidity_pct = NAN;

    pinMode(PIR_PIN, INPUT);
    dht.begin();

    leds.begin();
    leds.clear();
    leds.show();

    door.setPeriodHertz(50);
    door.attach(DOOR_SERVO, 500, 2400);
    door_set(false);

    clothes.setPeriodHertz(50);
    clothes.attach(CLOTHES_SERVO, 500, 2400);
    clothes_set(false);

    nfc.begin();
    nfc_ready = (nfc.getFirmwareVersion() != 0);
    if (nfc_ready) {
        nfc.SAMConfig();
    }

    const uint32_t now = millis();
    dht_last_ms = now;
    sensor_last_ms = now;
    lcd_last_ms = now;
    page_last_ms = now;
    draw();
}

void demo_smarthome_loop(void) {
    const uint32_t now = millis();

    state.uptime_s = now / 1000U;
    read_tag(now);
    door_timer(now);
    state.denied = denied_active(now);
    read_motion();

    if ((now - sensor_last_ms) >= SENSOR_MS) {
        sensor_last_ms = now;
        read_light_and_rain();
    }
    if ((now - dht_last_ms) >= DHT_READ_MS) {
        dht_last_ms = now;
        read_dht();
    }

    update_leds();

    if ((now - page_last_ms) >= PAGE_MS) {
        page_last_ms = now;
        page++;
    }
    if ((now - lcd_last_ms) >= LCD_MS) {
        lcd_last_ms = now;
        draw();
    }
}
