#ifndef DEMO_PIR_H
#define DEMO_PIR_H

// SR602 PIR on PIR_PIN, on its own. Motion shows on the 1602 LCD with a count
// of motion events, and the WS2812B strip on WS2812_PIN lights white while
// motion is detected.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_pir_setup(); }
//   loop()  { demo_pir_loop(); }

void demo_pir_setup(void);
void demo_pir_loop(void);

#endif
