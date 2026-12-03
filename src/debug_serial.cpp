// debug_serial.cpp - the UART trace behind the DEBUG feature flag.
// Nothing in here exists without -DDEBUG, so the no-flag build stays quiet.

#include <main.h>

#include <stdarg.h>
#include <stdio.h>

#ifdef DEBUG

void debug_serial_setup(void) {
    Serial.begin(DEBUG_SERIAL_BAUD);
}

void debug_serial_printf(const char *format, ...) {
    char line[DEBUG_SERIAL_LINE];
    va_list args;
    int written;

    va_start(args, format);
    written = vsnprintf(line, sizeof(line), format, args);
    va_end(args);

    if (written < 0) {
        return;
    }
    Serial.print(line);
}

#endif
