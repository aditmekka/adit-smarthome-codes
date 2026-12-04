// demo_pn532.cpp - PN532 tag reader, WS2812B status light and door servo.
//   idle                white
//   allowed tag read    door opens; light is green while it is open
//   tag not on the list red for PN532_DENY_MS
#include <main.h>
#include <Adafruit_PN532.h>
#include <Adafruit_NeoPixel.h>
#include <ESP32Servo.h>
#include <string.h>

// IRQ and RESET are not used over I2C. Any free GPIO will do.
static const uint8_t PN532_IRQ_PIN = 16;
static const uint8_t PN532_RESET_PIN = 17;

// Tags that are accepted, as the uppercase hex UID the LCD shows.
// Replace the placeholder with your own tag's UID.
static const char *const ALLOWED_UIDS[] = {
    "79151CE6",
};
static const size_t ALLOWED_UID_COUNT = sizeof(ALLOWED_UIDS) / sizeof(ALLOWED_UIDS[0]);

// Actual servo angles (0..180), written directly.
static const int DOOR_CLOSED_DEG = 95;
static const int DOOR_OPEN_DEG = 170;
static const uint32_t DOOR_OPEN_MS = 3000;

static const uint8_t DOOR_LED_COUNT = 8;  // number of WS2812B LEDs on the status strip
static const uint8_t DOOR_LED_BRIGHTNESS = 80;  // 0..255, caps the strip's output
static const uint32_t PN532_DENY_MS = 1500;

static const uint32_t NFC_POLL_TIMEOUT_MS = 50;
static const uint32_t PN532_REFRESH_MS = 250;

static Adafruit_PN532 nfc(PN532_IRQ_PIN, PN532_RESET_PIN, &Wire);
static Adafruit_NeoPixel status_leds(DOOR_LED_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);
static Servo door;

static bool nfc_ready;
static bool has_card;
static bool door_open;
static uint32_t door_open_since_ms;
static bool denied;
static uint32_t denied_since_ms;
static uint32_t last_refresh_ms;
static char last_uid[15];  // up to 7 bytes as hex, plus NUL

static void door_set(const bool open) {
    door_open = open;
    door.write(open ? DOOR_OPEN_DEG : DOOR_CLOSED_DEG);
}

static bool is_denied(const uint32_t now) {
    return denied && ((now - denied_since_ms) < PN532_DENY_MS);
}

static void uid_to_text(const uint8_t *uid, const uint8_t length) {
    size_t used = 0;

    for (uint8_t i = 0; i < length && i < 7; i++) {
        used += (size_t)snprintf(last_uid + used, sizeof(last_uid) - used,
                                 "%02X", uid[i]);
    }
}

static bool uid_is_allowed(void) {
    for (size_t i = 0; i < ALLOWED_UID_COUNT; i++) {
        if (strcmp(last_uid, ALLOWED_UIDS[i]) == 0) {
            return true;
        }
    }
    return false;
}

static void status_led_update(const uint32_t now) {
    uint32_t color = status_leds.Color(255, 255, 255);  // idle: white

    if (is_denied(now)) {
        color = status_leds.Color(255, 0, 0);
    } else if (door_open) {
        color = status_leds.Color(0, 255, 0);
    }

    status_leds.fill(color);
    status_leds.show();
}

static void demo_pn532_draw(const uint32_t now) {
    char top[DEMO_LCD_COLUMNS + 1];
    char bottom[DEMO_LCD_COLUMNS + 1];

    if (is_denied(now)) {
        snprintf(top, sizeof(top), "INVALID TAG");
    } else {
        snprintf(top, sizeof(top), "DOOR %s", door_open ? "OPEN" : "CLOSED");
    }

    if (!nfc_ready) {
        snprintf(bottom, sizeof(bottom), "NFC NOT FOUND");
    } else if (!has_card) {
        snprintf(bottom, sizeof(bottom), "TAP A TAG");
    } else {
        snprintf(bottom, sizeof(bottom), "%s", last_uid);
    }

    demo_lcd_print_line(0, top);
    demo_lcd_print_line(1, bottom);
}

void demo_pn532_setup(void) {
    status_leds.begin();
    status_leds.setBrightness(DOOR_LED_BRIGHTNESS);
    status_leds.clear();
    status_leds.show();

    door.setPeriodHertz(50);
    door.attach(DOOR_SERVO, 500, 2400);
    door_set(false);

    nfc.begin();
    nfc_ready = (nfc.getFirmwareVersion() != 0);
    if (nfc_ready) {
        nfc.SAMConfig();
    }

    last_refresh_ms = millis();
    demo_pn532_draw(last_refresh_ms);
}

void demo_pn532_loop(void) {
    const uint32_t now = millis();

    if (nfc_ready) {
        uint8_t uid[7];
        uint8_t uid_length = 0;

        if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uid_length,
                                    NFC_POLL_TIMEOUT_MS)) {
            uid_to_text(uid, uid_length);
            has_card = true;

            if (uid_is_allowed()) {
                denied = false;
                if (!door_open) {
                    door_set(true);
                    demo_buzzer_beep(100);  // accepted chirp
                }
                door_open_since_ms = now;  // holding a valid tag keeps it open
            } else if (!door_open) {
                if (!is_denied(now)) {
                    demo_buzzer_beep(400);  // invalid tag: long beep on a new denial
                }
                denied = true;
                denied_since_ms = now;
            }
        }
    }

    if (door_open && ((now - door_open_since_ms) >= DOOR_OPEN_MS)) {
        door_set(false);
    }

    status_led_update(now);

    if ((now - last_refresh_ms) >= PN532_REFRESH_MS) {
        last_refresh_ms = now;
        demo_pn532_draw(now);
    }
}
