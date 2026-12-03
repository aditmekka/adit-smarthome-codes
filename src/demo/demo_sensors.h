#ifndef DEMO_SENSORS_H
#define DEMO_SENSORS_H

// SR602 PIR, analog rain sensor, analog LDR and a DHT11, paged across the
// 1602 LCD that demo_lcd owns. Build with -DDEBUG and the same readings also
// stream to the USB-serial console once a second (115200 8N1).
//   setup() { demo_lcd_setup(); demo_sensors_setup(); }
//   loop()  { demo_sensors_loop(); }

void demo_sensors_setup(void);
void demo_sensors_loop(void);

#endif
