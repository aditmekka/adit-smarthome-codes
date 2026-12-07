#ifndef DEMO_SMARTHOME_H
#define DEMO_SMARTHOME_H

#include <Arduino.h>

// The whole house on one board: DHT11, LDR and WS2812B, PN532 door, rain and
// clothes servo, SR602 PIR, buzzer, and the 1602 LCD paging through readings.
// The IoT demo builds on this and adds the web server.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_buzzer_setup(); demo_smarthome_setup(); }
//   loop()  { demo_buzzer_update(); demo_smarthome_loop(); }

// Manual overrides. AUTO is the sensor-driven behaviour; the others hold the
// actuator until it is set back to AUTO.
typedef enum {
    DOOR_AUTO = 0,
    DOOR_FORCE_OPEN,
    DOOR_FORCE_CLOSED  // locked: allowed tags do not open it
} doorMode_t;

typedef enum {
    CLOTHES_AUTO = 0,
    CLOTHES_FORCE_IN,
    CLOTHES_FORCE_OUT
} clothesMode_t;

typedef enum {
    LEDS_AUTO = 0,
    LEDS_OFF  // darkens the idle white only; status colours still show
} ledMode_t;

typedef struct {
    float temperature_c;  // NAN until the first DHT11 read
    float humidity_pct;
    uint8_t light_pct;
    uint8_t led_pct;
    uint8_t wetness_pct;
    bool motion;
    uint32_t motion_events;
    bool door_open;
    doorMode_t door_mode;
    bool clothes_inside;
    clothesMode_t clothes_mode;
    ledMode_t led_mode;
    bool denied;
    bool has_card;
    char last_uid[15];  // uppercase hex, as on the LCD
    char ip[16];        // set by the IoT demo; empty when there is no network
    uint32_t uptime_s;
} smarthomeState_t;

void demo_smarthome_setup(void);
void demo_smarthome_loop(void);

const smarthomeState_t *demo_smarthome_state(void);
void demo_smarthome_set_door_mode(doorMode_t mode);
void demo_smarthome_set_clothes_mode(clothesMode_t mode);
void demo_smarthome_set_led_mode(ledMode_t mode);
void demo_smarthome_set_ip(const char *ip);

#endif
