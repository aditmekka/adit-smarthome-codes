// demo_lcd.cpp - 1602 LCD (HD44780) over I2C via a PCF8574 backpack.
// Row 0 is a boot splash, then uptime. Row 1 loops a marquee; every few
// seconds a custom-char house sprite blinks over it, then the marquee
// resumes. Entry points stay in main.cpp.

#include <main.h>

typedef enum {
    LCD_SCREEN_SPLASH = 0,
    LCD_SCREEN_IDLE,
    LCD_SCREEN_SPRITE
} lcdScreen_t;

typedef struct {
    lcdScreen_t screen;
    uint32_t screen_since_ms;
    uint32_t seconds;
    uint32_t last_tick_ms;
    uint32_t last_step_ms;
    uint16_t marquee_offset;
    uint8_t sprite_frame;
    bool redraw;
} lcdState_t;

static const uint8_t LCD_ADDR = 0x27;  // most backpacks ship at 0x27, some at 0x3F
static const uint8_t LCD_COLS = DEMO_LCD_COLUMNS;
static const uint8_t LCD_ROWS = DEMO_LCD_ROWS;

static const uint32_t LCD_SPLASH_MS = 1500;
static const uint32_t LCD_TICK_MS = 1000;
static const uint32_t LCD_MARQUEE_STEP_MS = 450;
static const uint32_t LCD_SPRITE_EVERY_S = 10;
static const uint32_t LCD_SPRITE_SHOW_MS = 3000;
static const uint32_t LCD_SPRITE_FRAME_MS = 400;

static const uint8_t LCD_SPRITE_COLUMN = 5;
static const uint8_t LCD_SPRITE_SLOT_OFF = 0;
static const uint8_t LCD_SPRITE_SLOT_ON = 1;

static const char LCD_MARQUEE_TEXT[] = "  SMART HOME  *  SYSTEM IDLE  ";
static const char LCD_SPRITE_LABEL[] = " HOME";

static LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// A house glyph in two frames: window dark, then lit. CGRAM slots 0 and 1.
static uint8_t sprite_house_off[8] = {0b00100, 0b01110, 0b11111, 0b10001,
                                      0b10101, 0b10001, 0b10001, 0b11111};
static uint8_t sprite_house_on[8] = {0b00100, 0b01110, 0b11111, 0b10001,
                                     0b11111, 0b11111, 0b10001, 0b11111};

static lcdState_t lcd_state;

void demo_lcd_print_at(uint8_t column, uint8_t row, const char *text) {
    lcd.setCursor(column, row);
    lcd.print(text);
}

// Prints a full-width field, so short values also wipe what was there.
void demo_lcd_print_line(uint8_t row, const char *text) {
    char line[LCD_COLS + 1];

    snprintf(line, sizeof(line), "%-*s", (int)LCD_COLS, text);
    demo_lcd_print_at(0, row, line);
}

static void lcd_draw_marquee(void) {
    const uint16_t text_len = (uint16_t)(sizeof(LCD_MARQUEE_TEXT) - 1);
    char window[LCD_COLS + 1];

    for (uint8_t column = 0; column < LCD_COLS; column++) {
        window[column] =
            LCD_MARQUEE_TEXT[(lcd_state.marquee_offset + column) % text_len];
    }
    window[LCD_COLS] = '\0';
    demo_lcd_print_line(1, window);
}

static void lcd_draw_sprite(void) {
    const uint8_t slot = (lcd_state.sprite_frame == 0) ? LCD_SPRITE_SLOT_OFF
                                                       : LCD_SPRITE_SLOT_ON;

    demo_lcd_print_line(1, "");
    lcd.setCursor(LCD_SPRITE_COLUMN, 1);
    lcd.write(slot);
    demo_lcd_print_at(LCD_SPRITE_COLUMN + 1, 1, LCD_SPRITE_LABEL);
}

static void lcd_draw_screen(void) {
    if (lcd_state.screen != LCD_SCREEN_SPLASH) {
        char uptime[LCD_COLS + 1];

        snprintf(uptime, sizeof(uptime), "up %lus", (unsigned long)lcd_state.seconds);
        demo_lcd_print_line(0, uptime);
    }

    switch (lcd_state.screen) {
    case LCD_SCREEN_SPLASH:
        demo_lcd_print_line(0, "SMART HOME");
        demo_lcd_print_line(1, "LCD 1602 I2C OK");
        break;
    case LCD_SCREEN_IDLE:
        lcd_draw_marquee();
        break;
    case LCD_SCREEN_SPRITE:
        lcd_draw_sprite();
        break;
    }
}

// Advances timers and picks the next screen. No I/O here on purpose.
static void lcd_update(const uint32_t now) {
    if ((now - lcd_state.last_tick_ms) >= LCD_TICK_MS) {
        lcd_state.last_tick_ms += LCD_TICK_MS;
        lcd_state.seconds++;
        lcd_state.redraw = true;
    }

    switch (lcd_state.screen) {
    case LCD_SCREEN_SPLASH:
        if ((now - lcd_state.screen_since_ms) >= LCD_SPLASH_MS) {
            lcd_state.screen = LCD_SCREEN_IDLE;
            lcd_state.marquee_offset = 0;
            lcd_state.last_step_ms = now;
            lcd_state.redraw = true;
        }
        break;

    case LCD_SCREEN_IDLE:
        if ((now - lcd_state.last_step_ms) >= LCD_MARQUEE_STEP_MS) {
            lcd_state.last_step_ms = now;
            lcd_state.marquee_offset++;
            if (lcd_state.marquee_offset >= (sizeof(LCD_MARQUEE_TEXT) - 1)) {
                lcd_state.marquee_offset = 0;
            }
            lcd_state.redraw = true;
        }
        if ((lcd_state.seconds > 0) &&
            ((lcd_state.seconds % LCD_SPRITE_EVERY_S) == 0)) {
            lcd_state.screen = LCD_SCREEN_SPRITE;
            lcd_state.screen_since_ms = now;
            lcd_state.sprite_frame = 0;
            lcd_state.last_step_ms = now;
            lcd_state.redraw = true;
        }
        break;

    case LCD_SCREEN_SPRITE:
        if ((now - lcd_state.screen_since_ms) >= LCD_SPRITE_SHOW_MS) {
            lcd_state.screen = LCD_SCREEN_IDLE;
            lcd_state.last_step_ms = now;
            lcd_state.redraw = true;
        } else if ((now - lcd_state.last_step_ms) >= LCD_SPRITE_FRAME_MS) {
            lcd_state.last_step_ms = now;
            lcd_state.sprite_frame ^= 1;
            lcd_state.redraw = true;
        }
        break;
    }
}

// Lists every address answering on the bus, so a blank screen can be traced
// to wiring instead of guessing at the backpack address. Call it from
// setup() once Serial is up; it is off the boot path to keep setup silent.
void demo_lcd_scan_bus(void) {
    uint8_t found = 0;

    Serial.println("I2C scan:");
    for (uint8_t addr = 1; addr < 0x7F; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf("  0x%02X\n", addr);
            found++;
        }
    }
    if (found == 0) {
        Serial.println("  none - check SDA/SCL, VCC, and the A0-A2 jumpers");
    }
}

void demo_lcd_setup(void) {
    Wire.begin(I2C_SDA, I2C_SCL);

    lcd.init();
    lcd.backlight();
    lcd.createChar(LCD_SPRITE_SLOT_OFF, sprite_house_off);
    lcd.createChar(LCD_SPRITE_SLOT_ON, sprite_house_on);

    lcd_state = lcdState_t{};
    lcd_state.screen = LCD_SCREEN_SPLASH;
    lcd_state.screen_since_ms = millis();
    lcd_state.last_tick_ms = lcd_state.screen_since_ms;
    lcd_state.last_step_ms = lcd_state.screen_since_ms;
    lcd_state.redraw = true;
}

void demo_lcd_loop(void) {
    const uint32_t now = millis();

    lcd_update(now);
    if (!lcd_state.redraw) {
        return;
    }
    lcd_state.redraw = false;
    lcd_draw_screen();
}
