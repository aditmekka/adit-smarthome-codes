#ifndef DEMO_BUZZER_H
#define DEMO_BUZZER_H

// Active-low buzzer on BUZZER_PIN: LOW sounds it, HIGH silences it. Shared by
// the demos, not a demo of its own.
//   setup()  { demo_buzzer_setup(); }    once, before the demo's setup
//   loop()   { demo_buzzer_update(); }   first thing, so beeps end on time
//   any demo { demo_buzzer_beep(ms); }   starts a beep without blocking

void demo_buzzer_setup(void);
void demo_buzzer_update(void);
void demo_buzzer_beep(uint32_t ms);

#endif
