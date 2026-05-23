#include "buttons.h"

ButtonDef BUTTONS[BUTTON_COUNT] = {
  { BTN_PIN_DPAD_UP,    "U",  "DPAD_UP"    },
  { BTN_PIN_DPAD_DOWN,  "D",  "DPAD_DOWN"  },
  { BTN_PIN_DPAD_LEFT,  "L",  "DPAD_LEFT"  },
  { BTN_PIN_DPAD_RIGHT, "R",  "DPAD_RIGHT" },
  { BTN_PIN_A,          "A",  "A"          },
  { BTN_PIN_B,          "B",  "B"          },
  { BTN_PIN_X,          "X",  "X"          },
  { BTN_PIN_Y,          "Y",  "Y"          },
  { BTN_PIN_START,      "ST", "START"      },
  { BTN_PIN_SELECT,     "SE", "SELECT"     },
  { BTN_PIN_HOME,       "HM", "HOME"       },
  { BTN_PIN_L,          "L",  "L"          },
  { BTN_PIN_R,          "R",  "R"          },
  { BTN_PIN_VOL_UP,     "V+", "VOL_UP"     },
  { BTN_PIN_VOL_DN,     "V-", "VOL_DN"     },
};

static bool     stable_state[BUTTON_COUNT];   // debounced - true = pressed
static bool     prev_stable[BUTTON_COUNT];    // for change detection
static bool     last_raw[BUTTON_COUNT];       // last raw read
static uint32_t last_change_ms[BUTTON_COUNT]; // when raw last changed
static bool     just_pressed[BUTTON_COUNT];   // edge flag, consumed by getter

static inline bool read_raw(uint8_t i) {
  // INPUT_PULLUP -> LOW means pressed
  return digitalRead(BUTTONS[i].pin) == LOW;
}

void buttons_init() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(BUTTONS[i].pin, INPUT_PULLUP);
  }
  // Brief settle for pullups before sampling
  delay(5);
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool r = read_raw(i);
    stable_state[i]   = r;
    prev_stable[i]    = r;
    last_raw[i]       = r;
    last_change_ms[i] = now;
    just_pressed[i]   = false;
    if (r) {
      Serial.print(F("WARNING: "));
      Serial.print(BUTTONS[i].longLabel);
      Serial.println(F(" stuck LOW on startup - check wiring"));
    }
  }
}

void buttons_update() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool r = read_raw(i);
    if (r != last_raw[i]) {
      last_raw[i]       = r;
      last_change_ms[i] = now;
    } else if ((now - last_change_ms[i]) >= DEBOUNCE_MS && r != stable_state[i]) {
      stable_state[i] = r;
      if (r) just_pressed[i] = true;
    }
  }
}

void buttons_print_summary() {
  Serial.print(F("BTNS:"));
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    Serial.print(' ');
    Serial.print(BUTTONS[i].shortLabel);
    Serial.print(':');
    Serial.print(stable_state[i] ? '1' : '0');
  }
}

void buttons_emit_change_events() {
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    if (stable_state[i] != prev_stable[i]) {
      Serial.print(stable_state[i] ? F("PRESSED: ") : F("RELEASED: "));
      Serial.println(BUTTONS[i].longLabel);
      prev_stable[i] = stable_state[i];
    }
  }
}

bool buttons_pressed(uint8_t id) {
  return (id < BUTTON_COUNT) ? stable_state[id] : false;
}

bool buttons_just_pressed(uint8_t id) {
  if (id >= BUTTON_COUNT) return false;
  bool v = just_pressed[id];
  just_pressed[id] = false;
  return v;
}

void buttons_set_pin(uint8_t id, uint8_t pin) {
  if (id >= BUTTON_COUNT) return;
  BUTTONS[id].pin = pin;
  pinMode(pin, INPUT_PULLUP);
}

void buttons_refresh() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(BUTTONS[i].pin, INPUT_PULLUP);
  }
  delay(2);
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool r = read_raw(i);
    stable_state[i]   = r;
    prev_stable[i]    = r;
    last_raw[i]       = r;
    last_change_ms[i] = now;
    just_pressed[i]   = false;
  }
}
