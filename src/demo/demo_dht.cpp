// demo_dht.cpp - DHT11 on DHT_PIN, temperature and humidity on the LCD.
#include <main.h>

// The DHT11 resolves whole degrees and whole percent and needs >= 1 s
// between reads. Failed reads keep the last good values on screen.
static const uint32_t DHT_READ_MS = 2000;

static DHT dht(DHT_PIN, DHT11);
static float temperature_c = NAN;
static float humidity_pct = NAN;
static uint32_t last_read_ms;

static void demo_dht_draw(void) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    if (isnan(temperature_c)) {
        snprintf(top, sizeof(top), "TEMP --C");
    } else {
        snprintf(top, sizeof(top), "TEMP %dC", (int)(temperature_c + 0.5f));
    }

    if (isnan(humidity_pct)) {
        snprintf(bottom, sizeof(bottom), "HUM --%%");
    } else {
        snprintf(bottom, sizeof(bottom), "HUM %d%%", (int)(humidity_pct + 0.5f));
    }

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_dht_setup(void) {
    dht.begin();
    last_read_ms = millis();
    demo_dht_draw();
}

void demo_dht_loop(void) {
    const uint32_t now = millis();

    if ((now - last_read_ms) < DHT_READ_MS) {
        return;
    }
    last_read_ms = now;

    const float temperature = dht.readTemperature();
    const float humidity = dht.readHumidity();

    if (!isnan(temperature) && !isnan(humidity)) {
        temperature_c = temperature;
        humidity_pct = humidity;
    }
    demo_dht_draw();
}
