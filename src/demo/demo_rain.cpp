// demo_rain.cpp - analog rain sensor on RAIN_PIN, wetness on the LCD, and the
// clothes servo on CLOTHES_SERVO: wet retracts inside, dry exposes outside.
#include <main.h>
#include <ESP32Servo.h>

static const uint32_t RAIN_REFRESH_MS = 250;
static const uint16_t ADC_FULL_SCALE = 4095;

// Cheap rain boards pull the analog output low as water bridges the pads.
// If yours climbs instead, make this false.
static const bool RAIN_WET_IS_LOW = true;

// Hysteresis on wetness (percent): the clothes only move when the reading
// crosses the far threshold, so a damp sensor does not make the servo chatter.
static const uint8_t RAIN_WET_PERCENT = 55;  // at or above: retract inside
static const uint8_t RAIN_DRY_PERCENT = 20;  // at or below: expose outside

// Actual servo angles (0..180), written directly. Outside is the centre of
// travel; inside is one end.
static const int CLOTHES_OUT_DEG = 82;
static const int CLOTHES_IN_DEG = 5;

static Servo clothes;
static bool clothes_inside;
static uint8_t wetness_pct;
static uint32_t last_refresh_ms;

static uint8_t rain_adc_to_pct(const uint16_t raw) {
    return (uint8_t)(((uint32_t)raw * 100U) / ADC_FULL_SCALE);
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

static void clothes_set(const bool inside) {
    clothes_inside = inside;
    clothes.write(inside ? CLOTHES_IN_DEG : CLOTHES_OUT_DEG);
}

static void demo_rain_draw(void) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    snprintf(top, sizeof(top), "RAIN %s %u%%", rain_label(wetness_pct),
             (unsigned)wetness_pct);
    snprintf(bottom, sizeof(bottom), "CLOTHES %s", clothes_inside ? "IN" : "OUT");

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_rain_setup(void) {
    clothes.setPeriodHertz(50);
    clothes.attach(CLOTHES_SERVO, 500, 2400);
    clothes_set(false);

    last_refresh_ms = millis();
}

void demo_rain_loop(void) {
    const uint32_t now = millis();

    if ((now - last_refresh_ms) < RAIN_REFRESH_MS) {
        return;
    }
    last_refresh_ms = now;

    const uint8_t level = rain_adc_to_pct((uint16_t)analogRead(RAIN_PIN));

    wetness_pct = RAIN_WET_IS_LOW ? (uint8_t)(100 - level) : level;

    if (!clothes_inside && (wetness_pct >= RAIN_WET_PERCENT)) {
        clothes_set(true);
        demo_buzzer_beep(200);  // rain: clothes going in
    } else if (clothes_inside && (wetness_pct <= RAIN_DRY_PERCENT)) {
        clothes_set(false);
    }
    demo_rain_draw();
}
