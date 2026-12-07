// demo_lcd.cpp - 1602 LCD (HD44780) over I2C via a PCF8574 backpack.
#include "main.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Prints a full-width field, so short values also wipe what was there.
void demo_lcd_print_line(uint8_t row, const char *text) {
    char line[DEMO_LCD_COLUMNS + 1];

    snprintf(line, sizeof(line), "%-*s", (int)DEMO_LCD_COLUMNS, text);
    lcd.setCursor(0, row);
    lcd.print(line);
}

void demo_lcd_setup(void) {
    Wire.begin(I2C_SDA, I2C_SCL);

    lcd.init();
    lcd.backlight();
}

void demo_lcd_startup(void){
    lcd.setCursor(0, 0);
    lcd.print("*-MONSTER CHIP-*");
    lcd.setCursor(0, 1);
    lcd.print("*--SMART HOME--*");
}

void demo_idling_loop(void) {

}
