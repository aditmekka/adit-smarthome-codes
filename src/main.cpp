#include <main.h>

void setup() {
    Serial.begin(115200);

    demo_lcd_setup();
    demo_lcd_startup();
    demo_buzzer_setup();
    delay(1500);

#if DEMO_ACTIVE == DEMO_DHT
    demo_dht_setup();
#elif DEMO_ACTIVE == DEMO_LDR
    demo_ldr_setup();
#elif DEMO_ACTIVE == DEMO_PN532
    demo_pn532_setup();
#elif DEMO_ACTIVE == DEMO_PIR
    demo_pir_setup();
#elif DEMO_ACTIVE == DEMO_RAIN
    demo_rain_setup();
#elif DEMO_ACTIVE == DEMO_SMARTHOME
    demo_smarthome_setup();
#elif DEMO_ACTIVE == DEMO_SMARTHOME_IOT
    demo_smarthome_iot_setup();
#endif
}

void loop() {
    demo_buzzer_update();

#if DEMO_ACTIVE == DEMO_DHT
    demo_dht_loop();
#elif DEMO_ACTIVE == DEMO_LDR
    demo_ldr_loop();
#elif DEMO_ACTIVE == DEMO_PN532
    demo_pn532_loop();
#elif DEMO_ACTIVE == DEMO_PIR
    demo_pir_loop();
#elif DEMO_ACTIVE == DEMO_RAIN
    demo_rain_loop();
#elif DEMO_ACTIVE == DEMO_SMARTHOME
    demo_smarthome_loop();
#elif DEMO_ACTIVE == DEMO_SMARTHOME_IOT
    demo_smarthome_iot_loop();
#endif
}
