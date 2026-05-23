// ============================================================================
// Nintimdo RP v2 - Phase 2 Controller Firmware
//
// Presents the handheld as a standard USB HID gamepad to the host
// (Raspberry Pi / RetroPie / Windows / Linux / macOS). 15 buttons +
// 4 analog axes + D-pad HAT switch. Vol+/Vol- send media keys.
//
// Board:    Teensy 4.1
// USB Type: Serial + Keyboard + Mouse + Joystick   <-- MUST be set in Tools menu
// CPU:      600 MHz
// Optimize: Faster
// ============================================================================

#include "config.h"
#include "buttons.h"
#include "sticks.h"
#include "battery.h"
#include "leds.h"

static uint32_t last_batt_ms = 0;
static uint8_t  cached_pct   = 100;

// ---------------------------------------------------------------------------
// D-pad -> HAT switch mapping. Teensy's Joystick.hat() takes degrees:
//   0 = N (up), 90 = E (right), 180 = S (down), 270 = W (left).
//   -1 = centered (no direction).
// Diagonals: 45/135/225/315.
// ---------------------------------------------------------------------------
static int16_t dpad_to_hat() {
  bool u = buttons_pressed(BID_DPAD_UP);
  bool d = buttons_pressed(BID_DPAD_DOWN);
  bool l = buttons_pressed(BID_DPAD_LEFT);
  bool r = buttons_pressed(BID_DPAD_RIGHT);
  if (u && r) return 45;
  if (d && r) return 135;
  if (d && l) return 225;
  if (u && l) return 315;
  if (u)      return 0;
  if (r)      return 90;
  if (d)      return 180;
  if (l)      return 270;
  return -1;
}

// ---------------------------------------------------------------------------
// Volume key handling. Sends KEY_MEDIA_VOLUME_INC / DEC on press, then
// auto-repeats while held (initial 400ms delay, 120ms repeat).
//
// Stored as parallel arrays rather than a struct - Arduino auto-generates
// function prototypes at the top of the .ino, and a struct used in a
// signature would be referenced before its declaration.
// ---------------------------------------------------------------------------
static const uint8_t  VOL_BID[2]   = { BID_VOL_UP, BID_VOL_DN };
static const uint16_t VOL_KEY[2]   = { KEY_MEDIA_VOLUME_INC, KEY_MEDIA_VOLUME_DEC };
static bool           vol_active[2]    = { false, false };
static uint32_t       vol_next_fire[2] = { 0, 0 };

static void send_media(uint16_t key) {
  // Teensy keyboard media keys are "press-then-release in one call".
  Keyboard.press(key);
  Keyboard.release(key);
}

static void update_vol_key(uint8_t i, uint32_t now) {
  bool held = buttons_pressed(VOL_BID[i]);
  if (held && !vol_active[i]) {
    // Just pressed.
    send_media(VOL_KEY[i]);
    vol_active[i]    = true;
    vol_next_fire[i] = now + VOL_REPEAT_INITIAL_MS;
  } else if (held && vol_active[i]) {
    // Held - repeat?
    if ((int32_t)(now - vol_next_fire[i]) >= 0) {
      send_media(VOL_KEY[i]);
      vol_next_fire[i] = now + VOL_REPEAT_RATE_MS;
    }
  } else if (!held && vol_active[i]) {
    // Released.
    vol_active[i] = false;
  }
}

// ---------------------------------------------------------------------------
// Push current button + stick state to the HID joystick report.
// ---------------------------------------------------------------------------
static void update_joystick() {
  // Face / shoulder / system buttons
  Joystick.button(HID_BTN_A,      buttons_pressed(BID_A));
  Joystick.button(HID_BTN_B,      buttons_pressed(BID_B));
  Joystick.button(HID_BTN_X,      buttons_pressed(BID_X));
  Joystick.button(HID_BTN_Y,      buttons_pressed(BID_Y));
  Joystick.button(HID_BTN_L,      buttons_pressed(BID_L));
  Joystick.button(HID_BTN_R,      buttons_pressed(BID_R));
  Joystick.button(HID_BTN_SELECT, buttons_pressed(BID_SELECT));
  Joystick.button(HID_BTN_START,  buttons_pressed(BID_START));
  Joystick.button(HID_BTN_HOME,   buttons_pressed(BID_HOME));

  // D-pad as HAT
  Joystick.hat(dpad_to_hat());

  // Analog sticks
  uint16_t lx, ly, rx, ry;
  sticks_read(&lx, &ly, &rx, &ry);
  Joystick.X(lx);         // left stick X
  Joystick.Y(ly);         // left stick Y
  Joystick.Z(rx);         // right stick X
  Joystick.Zrotate(ry);   // right stick Y
}

// ---------------------------------------------------------------------------
void setup() {
  buttons_init();
  sticks_init();
  battery_init();
  leds_init();

  // Manual send: we'll call Joystick.send_now() ourselves so reports are
  // synchronized with our 1kHz loop instead of fired per-call.
  Joystick.useManualSend(true);

  // Prime LED gauge.
  cached_pct = battery_voltage_to_percent(battery_read_voltage());
  leds_update(cached_pct);

  last_batt_ms = millis();
}

void loop() {
  uint32_t now = millis();

  // 1. Inputs
  buttons_update();

  // 2. Volume media keys (edge + repeat)
  update_vol_key(0, now);  // VOL_UP
  update_vol_key(1, now);  // VOL_DN

  // 3. Build + send HID report
  update_joystick();
  Joystick.send_now();

  // 4. 1Hz battery / LED gauge refresh
  if ((now - last_batt_ms) >= BATT_UPDATE_MS) {
    last_batt_ms = now;
    cached_pct = battery_voltage_to_percent(battery_read_voltage());
  }
  leds_update(cached_pct);

  // 5. Pace loop to ~1kHz
  delay(HID_POLL_MS);
}
