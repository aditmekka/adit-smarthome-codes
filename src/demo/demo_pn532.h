#ifndef DEMO_PN532_H
#define DEMO_PN532_H

// PN532 NFC reader on the I2C bus shared with the LCD (SDA 21 / SCL 22).
// An allowed tag opens the door servo for DOOR_OPEN_MS and turns the WS2812B
// green while it is open. The light is white when idle and red for a tag that
// is not allowed. The LCD shows the door state and the UID.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_pn532_setup(); }
//   loop()  { demo_pn532_loop(); }

void demo_pn532_setup(void);
void demo_pn532_loop(void);

#endif
