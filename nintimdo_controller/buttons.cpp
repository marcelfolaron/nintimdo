#include "buttons.h"

const ButtonDef BUTTONS[BUTTON_COUNT] = {
  { BTN_PIN_DPAD_UP,    "DPAD_UP"    },
  { BTN_PIN_DPAD_DOWN,  "DPAD_DOWN"  },
  { BTN_PIN_DPAD_LEFT,  "DPAD_LEFT"  },
  { BTN_PIN_DPAD_RIGHT, "DPAD_RIGHT" },
  { BTN_PIN_A,          "A"          },
  { BTN_PIN_B,          "B"          },
  { BTN_PIN_X,          "X"          },
  { BTN_PIN_Y,          "Y"          },
  { BTN_PIN_START,      "START"      },
  { BTN_PIN_SELECT,     "SELECT"     },
  { BTN_PIN_HOME,       "HOME"       },
  { BTN_PIN_L,          "L"          },
  { BTN_PIN_R,          "R"          },
  { BTN_PIN_VOL_UP,     "VOL_UP"     },
  { BTN_PIN_VOL_DN,     "VOL_DN"     },
};

static bool     stable[BUTTON_COUNT];
static bool     last_raw[BUTTON_COUNT];
static uint32_t last_change_ms[BUTTON_COUNT];
static bool     just_pressed[BUTTON_COUNT];
static bool     just_released[BUTTON_COUNT];

static inline bool read_raw(uint8_t i) {
  return digitalRead(BUTTONS[i].pin) == LOW;
}

void buttons_init() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(BUTTONS[i].pin, INPUT_PULLUP);
  }
  delay(5);
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool r = read_raw(i);
    stable[i]         = r;
    last_raw[i]       = r;
    last_change_ms[i] = now;
    just_pressed[i]   = false;
    just_released[i]  = false;
  }
}

void buttons_update() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool r = read_raw(i);
    if (r != last_raw[i]) {
      last_raw[i]       = r;
      last_change_ms[i] = now;
    } else if ((now - last_change_ms[i]) >= DEBOUNCE_MS && r != stable[i]) {
      stable[i] = r;
      if (r) just_pressed[i]  = true;
      else   just_released[i] = true;
    }
  }
}

bool buttons_pressed(uint8_t id) {
  return (id < BUTTON_COUNT) ? stable[id] : false;
}

bool buttons_just_pressed(uint8_t id) {
  if (id >= BUTTON_COUNT) return false;
  bool v = just_pressed[id];
  just_pressed[id] = false;
  return v;
}

bool buttons_just_released(uint8_t id) {
  if (id >= BUTTON_COUNT) return false;
  bool v = just_released[id];
  just_released[id] = false;
  return v;
}
