// demo_buzzer.cpp - active-low buzzer on BUZZER_PIN, non-blocking beeps.
#include <main.h>

static bool buzzer_on;
static uint32_t buzzer_since_ms;
static uint32_t buzzer_len_ms;

void demo_buzzer_setup(void) {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, HIGH);  // active low: HIGH is silent
    buzzer_on = false;
}

void demo_buzzer_beep(const uint32_t ms) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzer_on = true;
    buzzer_since_ms = millis();
    buzzer_len_ms = ms;
}

void demo_buzzer_update(void) {
    if (buzzer_on && ((millis() - buzzer_since_ms) >= buzzer_len_ms)) {
        digitalWrite(BUZZER_PIN, HIGH);
        buzzer_on = false;
    }
}
