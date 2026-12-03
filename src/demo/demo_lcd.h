#ifndef DEMO_LCD_H
#define DEMO_LCD_H

#include <Arduino.h>

#define DEMO_LCD_COLUMNS 16
#define DEMO_LCD_ROWS 2

// 1602 LCD over I2C (PCF8574 backpack). Wire the calls into main.cpp:
//   setup() { ...; demo_lcd_setup(); }
//   loop()  { ...; demo_lcd_loop();  }

void demo_lcd_setup(void);
void demo_lcd_loop(void);

// Optional wiring probe: prints every address answering on the bus.
// Call from setup() after Serial.begin() when the screen stays blank.
void demo_lcd_scan_bus(void);

// Drawing surface for other modules. demo_lcd_setup() must run first.
// print_line pads the row to full width, so stale characters get wiped.
void demo_lcd_print_at(uint8_t column, uint8_t row, const char *text);
void demo_lcd_print_line(uint8_t row, const char *text);

#endif
