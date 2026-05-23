#include "leds.h"

static const uint8_t LED_PINS[5] = { LED_1, LED_2, LED_3, LED_4, LED_5 };

static inline void set_led(uint8_t i, bool on) {
  digitalWrite(LED_PINS[i], on ? HIGH : LOW);
}

void leds_init() {
  for (uint8_t i = 0; i < 5; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }
}

void leds_sweep_test() {
  // 1 -> 5, each on for 200ms, others off
  for (uint8_t i = 0; i < 5; i++) {
    for (uint8_t j = 0; j < 5; j++) set_led(j, j == i);
    delay(200);
  }
  for (uint8_t i = 0; i < 5; i++) set_led(i, false);
}

// Returns how many LEDs should be SOLID at this percent (excluding the blinking one).
// Implements spec sec 1.5/2.6 with the under-20% blink-only-LED1 rule.
static uint8_t solid_count_for_percent(uint8_t pct) {
  if (pct >= 90) return 5;
  if (pct >= 80) return 4;
  if (pct >= 60) return 3;
  if (pct >= 40) return 2;
  if (pct >= 20) return 1;
  return 0;  // <20% -> LED1 blinks, none solid
}

void leds_update(uint8_t percent) {
  bool warnBlink = ((millis() / 250) & 1);   // 2 Hz - low battery
  uint8_t solid  = solid_count_for_percent(percent);

  if (percent < 20) {
    // LED1 blinks, others off (warning).
    set_led(0, warnBlink);
    for (uint8_t i = 1; i < 5; i++) set_led(i, false);
    return;
  }
  for (uint8_t i = 0; i < 5; i++) {
    set_led(i, i < solid);
  }
}
