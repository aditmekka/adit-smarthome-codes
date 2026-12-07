#ifndef DEMO_SMARTHOME_IOT_H
#define DEMO_SMARTHOME_IOT_H

// The whole house from demo_smarthome, plus a web server on the ESP32's own
// Wi-Fi access point. Join the "SMART-HOME" network and open http://192.168.4.1
// to see telemetry and drive the door, clothes, lights and buzzer by hand.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_buzzer_setup(); demo_smarthome_iot_setup(); }
//   loop()  { demo_buzzer_update(); demo_smarthome_iot_loop(); }
//
// Telemetry: GET /api/status returns JSON.
// Controls:  POST /api/door?mode=auto|open|close
//            POST /api/clothes?mode=auto|in|out
//            POST /api/leds?mode=auto|off
//            POST /api/beep?ms=200

void demo_smarthome_iot_setup(void);
void demo_smarthome_iot_loop(void);

#endif
