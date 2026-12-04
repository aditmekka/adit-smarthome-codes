// demo_ldr.cpp - LDR on LDR_PIN drives a WS2812B strip on WS2812_PIN.
// Light level is shown on the LCD; the LEDs fade in as the room gets darker.
#include <main.h>
#include <Adafruit_NeoPixel.h>

#define LDR_LED_COUNT 4  // number of WS2812B LEDs on the strip

static const uint32_t LDR_SAMPLE_MS = 200;
static const uint16_t ADC_FULL_SCALE = 4095;
static const uint8_t LDR_MAX_BRIGHTNESS = 80;  // 0..255, caps the strip's output

// Divider wiring: true when the LDR sits on the 3.3 V side, so more light
// reads a higher ADC value. Flip it if the readings go the wrong way.
static const bool LDR_BRIGHT_IS_HIGH = false;

// The LEDs stay off until the room is this dark (percent), then ramp to full.
static const uint8_t LDR_DARK_ON_PCT = 40;

// Warm white.
static const uint8_t LED_R = 255;
static const uint8_t LED_G = 180;
static const uint8_t LED_B = 90;

static Adafruit_NeoPixel strip(LDR_LED_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);
static uint8_t light_pct;
static uint8_t led_pct;
static uint32_t last_sample_ms;

static uint8_t ldr_adc_to_pct(const uint16_t raw) {
    return (uint8_t)(((uint32_t)raw * 100U) / ADC_FULL_SCALE);
}

static void ldr_apply_darkness(const uint8_t darkness_pct) {
    uint8_t brightness = 0;

    if (darkness_pct >= LDR_DARK_ON_PCT) {
        brightness = (uint8_t)map(darkness_pct, LDR_DARK_ON_PCT, 100, 0,
                                  LDR_MAX_BRIGHTNESS);
    }

    strip.setBrightness(brightness);
    strip.fill(strip.Color(LED_R, LED_G, LED_B));
    strip.show();
    led_pct = (uint8_t)(((uint32_t)brightness * 100U) / 255U);
}

static void demo_ldr_draw(void) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    snprintf(top, sizeof(top), "LIGHT %u%%", (unsigned)light_pct);
    snprintf(bottom, sizeof(bottom), "LEDS  %u%%", (unsigned)led_pct);

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_ldr_setup(void) {
    strip.begin();
    strip.clear();
    strip.show();

    last_sample_ms = millis();
}

void demo_ldr_loop(void) {
    const uint32_t now = millis();

    if ((now - last_sample_ms) < LDR_SAMPLE_MS) {
        return;
    }
    last_sample_ms = now;

    const uint8_t level = ldr_adc_to_pct((uint16_t)analogRead(LDR_PIN));

    light_pct = LDR_BRIGHT_IS_HIGH ? level : (uint8_t)(100 - level);
    ldr_apply_darkness((uint8_t)(100 - light_pct));
    demo_ldr_draw();
}
