#ifndef DEMO_LCD_H
#define DEMO_LCD_H

#include <Arduino.h>

#define DEMO_LCD_COLUMNS 16
#define DEMO_LCD_ROWS 2

void demo_lcd_setup(void);
void demo_lcd_startup(void);

// Drawing surface for the sensor demos. demo_lcd_setup() must run first.
// print_line pads the row to full width, so stale characters get wiped.
void demo_lcd_print_line(uint8_t row, const char *text);

#endif
