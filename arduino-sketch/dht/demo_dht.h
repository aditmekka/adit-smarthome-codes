#ifndef DEMO_DHT_H
#define DEMO_DHT_H

// DHT11 on DHT_PIN. Temperature and humidity are shown on the 1602 LCD.
//   setup() { demo_lcd_setup(); demo_lcd_startup(); demo_dht_setup(); }
//   loop()  { demo_dht_loop(); }

void demo_dht_setup(void);
void demo_dht_loop(void);

#endif
