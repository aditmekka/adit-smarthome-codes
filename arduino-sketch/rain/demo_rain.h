#ifndef DEMO_RAIN_H
#define DEMO_RAIN_H

// Analog rain sensor on RAIN_PIN. Wetness is shown on the 1602 LCD and drives
// the clothes servo on CLOTHES_SERVO: wet retracts the clothes inside
// (CLOTHES_IN_DEG), dry exposes them to the outside (CLOTHES_OUT_DEG).
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_rain_setup(); }
//   loop()  { demo_rain_loop(); }

void demo_rain_setup(void);
void demo_rain_loop(void);

#endif
