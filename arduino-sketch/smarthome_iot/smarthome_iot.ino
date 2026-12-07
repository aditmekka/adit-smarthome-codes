// smarthome_iot.ino - Arduino IDE version of the smart home with web control demo.
//
// Generated from src/demo by arduino-sketch/sync.py; do not edit by hand.
// Change src/demo (or include/pins.h), then run:
//     python arduino-sketch/sync.py
//
// Board:     ESP32 DevKit (esp32doit-devkit-v1)
// Libraries: LiquidCrystal_I2C, DHT sensor library, Adafruit Unified Sensor, Adafruit NeoPixel, Adafruit PN532, ESP32Servo
//            Bundled under arduino-sketch/libraries; run
//            install_libraries.cmd (Windows) or install_libraries.sh.
//
// setup() and loop() mirror src/main.cpp.

#include "main.h"

void setup() {
    Serial.begin(115200);

    demo_lcd_setup();
    demo_lcd_startup();
    demo_buzzer_setup();
    delay(1500);

    demo_smarthome_iot_setup();
}

void loop() {
    demo_buzzer_update();
    demo_smarthome_iot_loop();
}
