#include <main.h>

void setup() {
    Serial.begin(115200);

    demo_lcd_setup();
    demo_sensors_setup();
}

void loop() {
    // demo_sensors_loop() owns the screen; swap for demo_lcd_loop() to run
    // the idle-screen demo instead, never both.
    demo_sensors_loop();
}
