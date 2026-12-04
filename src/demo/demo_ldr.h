#ifndef DEMO_LDR_H
#define DEMO_LDR_H

// LDR on LDR_PIN. The light level is shown on the 1602 LCD and drives the
// WS2812B strip on WS2812_PIN: the darker the room, the brighter the LEDs.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_ldr_setup(); }
//   loop()  { demo_ldr_loop(); }

void demo_ldr_setup(void);
void demo_ldr_loop(void);

#endif
