#ifndef DEBUG_SERIAL_H
#define DEBUG_SERIAL_H

#include <Arduino.h>

// UART trace behind the DEBUG feature flag - `build_flags = -DDEBUG` in
// platformio.ini. With the flag off both calls below collapse to nothing, so
// no format strings, no UART start-up and no console chatter reach the board.

#define DEBUG_SERIAL_BAUD 115200
#define DEBUG_SERIAL_LINE 160

#ifdef DEBUG

// Brings the USB-serial console up; call it first in setup().
void debug_serial_setup(void);

// printf() over Serial. `format` carries its own "\n". Lines longer than
// DEBUG_SERIAL_LINE - 1 are cut, never split across several writes.
void debug_serial_printf(const char *format, ...);

#else

static inline void debug_serial_setup(void) {
}

static inline void debug_serial_printf(const char *format, ...) {
    (void)format;
}

#endif

#endif
