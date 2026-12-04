#ifndef MAIN_H
#define MAIN_H

#include <Arduino.h>
#include <pins.h>

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

#include <demo/demo_lcd.h>
#include <demo/demo_buzzer.h>
#include <demo/demo_dht.h>
#include <demo/demo_ldr.h>
#include <demo/demo_pn532.h>
#include <demo/demo_pir.h>
#include <demo/demo_rain.h>
#include <demo/demo_smarthome.h>
#include <demo/demo_smarthome_iot.h>

// Which demo runs. Each one owns the LCD, and some own servos, so flash one
// at a time: DEMO_DHT, DEMO_LDR, DEMO_PN532, DEMO_PIR, DEMO_RAIN,
// DEMO_SMARTHOME or DEMO_SMARTHOME_IOT (the house plus the web server).
#define DEMO_DHT 1
#define DEMO_LDR 2
#define DEMO_PN532 3
#define DEMO_RAIN 4
#define DEMO_PIR 5
#define DEMO_SMARTHOME 6
#define DEMO_SMARTHOME_IOT 7

// The web flasher builds each demo with -DDEMO_ACTIVE=<id>, so the default
// only applies to a plain local build.
#ifndef DEMO_ACTIVE
#define DEMO_ACTIVE DEMO_SMARTHOME_IOT
#endif

#endif
