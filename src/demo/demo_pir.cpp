// demo_pir.cpp - SR602 PIR on PIR_PIN by itself. Motion shows on the LCD with
// an event count; the WS2812B strip lights white while the PIR reads HIGH.
#include <main.h>
#include <Adafruit_NeoPixel.h>

static const uint8_t PIR_LED_COUNT = 4;  // number of WS2812B LEDs on the strip
static const uint8_t PIR_LED_BRIGHTNESS = 80;  // 0..255, caps the strip's output
static const uint32_t PIR_REFRESH_MS = 250;

static Adafruit_NeoPixel strip(PIR_LED_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);
static bool motion;
static bool leds_on;
static uint32_t events;
static uint32_t last_refresh_ms;

static void demo_pir_draw(void) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    snprintf(top, sizeof(top), "PIR %s", motion ? "MOTION" : "CLEAR");
    snprintf(bottom, sizeof(bottom), "EVENTS %lu", (unsigned long)events);

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_pir_setup(void) {
    pinMode(PIR_PIN, INPUT);

    strip.begin();
    strip.setBrightness(PIR_LED_BRIGHTNESS);
    strip.clear();
    strip.show();

    motion = false;
    events = 0;
    last_refresh_ms = millis();
    demo_pir_draw();
}

void demo_pir_loop(void) {
    const uint32_t now = millis();
    const bool detected = (digitalRead(PIR_PIN) == HIGH);

    if (detected && !motion) {
        events++;
        demo_buzzer_beep(40);  // short chirp per motion event
    }
    motion = detected;

    // Only touch the strip when its state changes; show() blocks interrupts.
    if (motion != leds_on) {
        leds_on = motion;
        strip.fill(motion ? strip.Color(255, 255, 255) : 0);
        strip.show();
    }

    if ((now - last_refresh_ms) >= PIR_REFRESH_MS) {
        last_refresh_ms = now;
        demo_pir_draw();
    }
}
