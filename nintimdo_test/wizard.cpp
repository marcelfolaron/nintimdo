#include "wizard.h"
#include "buttons.h"
#include "battery.h"
#include "leds.h"
#include "sticks.h"

// ----------------------------------------------------------------------------
// Reserved pins - NOT scanned as button candidates. Keep in sync with config.h
// (LEDs, sticks, battery, I2C, charge status, onboard LED).
// ----------------------------------------------------------------------------
static const uint8_t LED_PINS_LIST[5] = { LED_1, LED_2, LED_3, LED_4, LED_5 };

// Only pins we're certain about are excluded from button scanning.
static bool is_reserved_pin(uint8_t pin) {
  if (pin == 13) return true;                       // onboard LED (Teensy 4.1)
//  if (pin == 18 || pin == 19) return true;          // I2C0 (used by MPU-6050)
  if (pin == 24 || pin == 25 || pin == 40 || pin == 41) return true;  // analog sticks (user-specified)
  if (pin == 26) return true;                       // battery ADC (user-specified)
  for (uint8_t i = 0; i < 5; i++) if (pin == LED_PINS_LIST[i]) return true;
  return false;
}

// Candidate digital pins on Teensy 4.1, excluding reserved.
// Pins 0..41 minus reserved.
static uint8_t scan_pins[64];
static uint8_t scan_count = 0;

static void build_scan_list() {
  scan_count = 0;
  for (uint8_t p = 0; p <= 41; p++) {
    if (!is_reserved_pin(p)) scan_pins[scan_count++] = p;
  }
}

static void scan_pinmode_all() {
  for (uint8_t i = 0; i < scan_count; i++) {
    pinMode(scan_pins[i], INPUT_PULLUP);
  }
}

// Pins that are LOW at the start of button discovery (stuck low / always-on
// due to wiring) - excluded from press-detection so they don't block us.
static uint8_t baseline_low[64];
static uint8_t baseline_low_n = 0;

static bool is_baseline_low(uint8_t p) {
  for (uint8_t i = 0; i < baseline_low_n; i++) if (baseline_low[i] == p) return true;
  return false;
}

static void capture_baseline() {
  baseline_low_n = 0;
  // Quick settle for pullups, then sample twice and require both LOW.
  delay(5);
  for (uint8_t i = 0; i < scan_count; i++) {
    uint8_t p = scan_pins[i];
    if (digitalRead(p) == LOW) {
      delayMicroseconds(200);
      if (digitalRead(p) == LOW) baseline_low[baseline_low_n++] = p;
    }
  }
}

// Returns first pin currently reading LOW (pressed) that is NOT in baseline_low
// and NOT already assigned. Returns 255 if none.
static uint8_t scan_first_pressed(const uint8_t* assigned, uint8_t assigned_n) {
  for (uint8_t i = 0; i < scan_count; i++) {
    uint8_t p = scan_pins[i];
    if (is_baseline_low(p)) continue;
    bool skip = false;
    for (uint8_t j = 0; j < assigned_n; j++) {
      if (assigned[j] == p) { skip = true; break; }
    }
    if (!skip && digitalRead(p) == LOW) return p;
  }
  return 255;
}

static bool scan_all_released() {
  for (uint8_t i = 0; i < scan_count; i++) {
    if (is_baseline_low(scan_pins[i])) continue;
    if (digitalRead(scan_pins[i]) == LOW) return false;
  }
  return true;
}

// Print every scannable pin's state, one line, compact.
static void print_pin_state_snapshot() {
  Serial.print(F("   pins LOW now: "));
  bool any = false;
  for (uint8_t p = 0; p <= 41; p++) {
    if (p == 13 || p == 18 || p == 19) continue;
    if (digitalRead(p) == LOW) {
      Serial.print(p); Serial.print(' ');
      any = true;
    }
  }
  if (!any) Serial.print(F("(none)"));
  Serial.println();
}

// ----------------------------------------------------------------------------
// Wizard state machine
// ----------------------------------------------------------------------------
enum WizStep {
  WIZ_MENU,
  WIZ_LED_SWEEP,
  WIZ_LED_CONFIRM,
  WIZ_BTN_INTRO,
  WIZ_BTN_DISCOVER,
  WIZ_BATTERY_READ,
  WIZ_STICK_MAP_INTRO,
  WIZ_STICK_MAP_LX,       // discover which analog pin is L-X by pushing LEFT
  WIZ_STICK_MAP_LY,
  WIZ_STICK_MAP_RX,
  WIZ_STICK_MAP_RY,
  WIZ_STICK_CAL_HANDOFF,
  WIZ_STICK_CAL_WAIT,
  WIZ_EXPORT,
  WIZ_DONE,
};

static WizStep   step       = WIZ_MENU;
static bool      active     = true;
static bool      prompted   = false;
static uint32_t  step_t0    = 0;
static char      last_serial = 0;       // single-char input buffer
static bool      scan_mode  = false;    // live pin-scan diagnostic
static uint32_t  scan_last_print = 0;
static uint32_t  scan_last_state[2] = {0, 0};  // 64-bit pin state, debounced

// When true, the next step that finishes returns to the menu instead of
// chaining to the next step. Set when the user picks a numbered menu entry.
static bool      single_step = false;

// Wizard-local "discovered" state. Cleared at start, populated as we go.
static uint8_t   btn_pin[BUTTON_COUNT];   // discovered button pins
static uint8_t   btn_idx = 0;             // which button we're currently discovering
static bool      btn_skipped[BUTTON_COUNT];

// Analog-stick discovery
struct StickAxisMap {
  uint8_t  pin;        // discovered analog pin (Teensy A-numbered)
  bool     invert;     // true if push-positive-direction made raw decrease
};
static StickAxisMap stick_lx, stick_ly, stick_rx, stick_ry;
static int16_t      stick_centers[4];  // raw centers captured at intro

static bool led_test_passed = true;

// ---- helpers ----
static void print_header(const char* title) {
  Serial.println();
  Serial.println(F("---------------------------------------------------"));
  Serial.print(F(" ")); Serial.println(title);
  Serial.println(F("---------------------------------------------------"));
}

static void prompt(const char* msg) {
  Serial.print(F(">> ")); Serial.println(msg);
}

static void consume_input() {
  last_serial = 0;
}

static bool got_yes()   { return last_serial == 'y' || last_serial == 'Y'; }
static bool got_no()    { return last_serial == 'n' || last_serial == 'N'; }
static bool got_skip()  { return last_serial == 's' || last_serial == 'S'; }
static bool got_enter() { return last_serial == '\n' || last_serial == '\r' || last_serial == ' '; }

// Names paired to ButtonId index, in the order we discover them.
static const char* btn_long_label(uint8_t id) {
  return BUTTONS[id].longLabel;
}

// ---- entry points ----
void wizard_init() {
  active = true;
  step = WIZ_MENU;
  prompted = false;
  single_step = false;
  step_t0 = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    btn_pin[i]     = 255;
    btn_skipped[i] = false;
  }
  btn_idx = 0;
  stick_lx = {255, false};
  stick_ly = {255, false};
  stick_rx = {255, false};
  stick_ry = {255, false};
  build_scan_list();
}

bool wizard_is_active() { return active; }

void wizard_consume_serial(char c) {
  // First non-zero char per loop tick wins. consume_input() clears between steps.
  if (!last_serial && c) last_serial = c;
}

// ---- per-step handlers ----
static void return_to_menu_or_advance(WizStep next) {
  if (single_step) {
    single_step = false;
    step = WIZ_MENU;
  } else {
    step = next;
  }
  prompted = false;
}

static void on_menu() {
  if (!prompted) {
    print_header("NINTIMDO RP v2 - SETUP MENU");
    Serial.println(F("Pick a step by number, or press Enter to run them all in order."));
    Serial.println();
    Serial.println(F("  1) LED test"));
    Serial.println(F("  2) Button discovery"));
    Serial.println(F("  3) Battery read"));
    Serial.println(F("  4) Stick mapping"));
    Serial.println(F("  5) Stick range calibration"));
    Serial.println(F("  6) Export config"));
    Serial.println();
    Serial.println(F("  s      = SKIP wizard (drop to normal test loop)"));
    Serial.println(F("  y / n  = answer yes/no prompts during a step"));
    Serial.println();
    prompted = true;
  }
  if (last_serial == 'X' || got_skip()) {
    active = false;
    Serial.println(F("[wizard skipped - dropping into normal test loop]"));
    consume_input();
    return;
  }
  if (got_enter()) {
    consume_input();
    single_step = false;
    step = WIZ_LED_SWEEP;
    prompted = false;
    return;
  }
  char c = last_serial;
  if (c >= '1' && c <= '6') {
    consume_input();
    single_step = true;
    prompted = false;
    switch (c) {
      case '1': step = WIZ_LED_SWEEP;         break;
      case '2': step = WIZ_BTN_INTRO;         break;
      case '3': step = WIZ_BATTERY_READ;      break;
      case '4': step = WIZ_STICK_MAP_INTRO;   break;
      case '5': step = WIZ_STICK_CAL_HANDOFF; break;
      case '6': step = WIZ_EXPORT;            break;
    }
  }
}

static void on_led_sweep() {
  if (!prompted) {
    print_header("STEP 1 of 6: LED test");
    Serial.print(F("Watching LEDs on pins: "));
    for (uint8_t i = 0; i < 5; i++) { Serial.print(LED_PINS_LIST[i]); Serial.print(' '); }
    Serial.println();
    Serial.println(F("Each LED will light for ~700ms in sequence."));
    prompted = true;
    step_t0 = millis();
  }
  uint32_t elapsed = millis() - step_t0;
  uint32_t total_per_led = 700;
  uint8_t idx = elapsed / total_per_led;
  if (idx >= 5) {
    for (uint8_t i = 0; i < 5; i++) digitalWrite(LED_PINS_LIST[i], LOW);
    step = WIZ_LED_CONFIRM;
    prompted = false;
    return;
  }
  for (uint8_t i = 0; i < 5; i++) {
    digitalWrite(LED_PINS_LIST[i], i == idx ? HIGH : LOW);
  }
  Serial.print(F("  LED ")); Serial.print(idx + 1);
  Serial.print(F(" (pin ")); Serial.print(LED_PINS_LIST[idx]);
  Serial.println(F(")"));
  // throttle the print to ~once per LED by sleeping the rest of the slot.
  // We rely on the loop's natural pacing; print only on transition.
  // To avoid spam: only print when idx changes - tracked by static.
}

static void on_led_confirm() {
  if (!prompted) {
    Serial.println();
    prompt("Did all 5 LEDs light up in order 1->5? (y/n)");
    prompted = true;
  }
  if (got_yes()) {
    led_test_passed = true;
    Serial.println(F("[ok] LED test passed."));
    consume_input();
    return_to_menu_or_advance(WIZ_BTN_INTRO);
  } else if (got_no()) {
    led_test_passed = false;
    Serial.println(F("[!]  Note: at least one LED is wrong. Check wiring and pin"));
    Serial.println(F("     numbers in config.h (LED_1..LED_5). Continuing for now."));
    consume_input();
    return_to_menu_or_advance(WIZ_BTN_INTRO);
  }
}

static void on_btn_intro() {
  if (!prompted) {
    print_header("STEP 2 of 6: BUTTON DISCOVERY");
    Serial.println(F("I'll ask you to press each button one at a time. As soon as"));
    Serial.println(F("I see a pin pulled LOW, I'll record it as that button."));
    Serial.println(F("Controls:"));
    Serial.println(F("  s     = SKIP this button (don't have it / not wired)"));
    Serial.println(F("  SCAN  = enter live diagnostic mode (shows all LOW pins)"));
    Serial.println();
    Serial.println(F("Tip: if a press isn't being seen, type SCAN and press the"));
    Serial.println(F("button - you'll see exactly which pin number (if any) goes LOW."));
    Serial.println();
    prompt("Make sure NO buttons are pressed, then press Enter.");
    prompted = true;
  }
  if (got_enter()) {
    consume_input();
    scan_pinmode_all();
    capture_baseline();
    btn_idx = 0;

    Serial.print(F("   Scanning ")); Serial.print(scan_count);
    Serial.println(F(" candidate pins:"));
    Serial.print(F("   "));
    for (uint8_t i = 0; i < scan_count; i++) {
      Serial.print(scan_pins[i]); Serial.print(' ');
    }
    Serial.println();
    if (baseline_low_n > 0) {
      Serial.print(F("   [warn] These pins are LOW at rest (excluded from discovery): "));
      for (uint8_t i = 0; i < baseline_low_n; i++) {
        Serial.print(baseline_low[i]); Serial.print(' ');
      }
      Serial.println();
      Serial.println(F("   If a real button is on one of those pins, fix the wiring then re-run."));
    }
    Serial.println();

    step = WIZ_BTN_DISCOVER;
    prompted = false;
  }
}

static void on_btn_discover() {
  if (btn_idx >= BUTTON_COUNT) {
    Serial.println();
    Serial.println(F("[ok] Button discovery complete."));
    return_to_menu_or_advance(WIZ_BATTERY_READ);
    return;
  }

  static enum { PHASE_PROMPT, PHASE_WAIT_RELEASE, PHASE_WAIT_PRESS, PHASE_DEBOUNCE } phase;
  static uint32_t phase_t0 = 0;
  static uint8_t  candidate = 255;

  if (!prompted) {
    Serial.print(F(">> Press the ")); Serial.print(btn_long_label(btn_idx));
    Serial.println(F(" button now (s=skip, SCAN=diagnose)..."));
    prompted = true;
    phase = scan_all_released() ? PHASE_WAIT_PRESS : PHASE_WAIT_RELEASE;
    phase_t0 = millis();
    candidate = 255;
  }

  if (got_skip()) {
    btn_skipped[btn_idx] = true;
    Serial.print(F("   [skipped: ")); Serial.print(btn_long_label(btn_idx)); Serial.println(F("]"));
    btn_idx++;
    prompted = false;
    consume_input();
    return;
  }

  // Diagnostic timeout: after 6s of no press detected, print pin snapshot once.
  static bool warned_this_button = false;
  if (btn_idx < BUTTON_COUNT && !warned_this_button &&
      (millis() - phase_t0) > 6000 && phase != PHASE_DEBOUNCE) {
    Serial.println(F("   [warn] No press detected in 6 seconds."));
    print_pin_state_snapshot();
    Serial.println(F("   Try: hold the button while watching the line above re-print."));
    Serial.println(F("   Or type SCAN to enter the live diagnostic, END to leave it."));
    warned_this_button = true;
  }
  // Reset warning flag when we advance buttons.
  if (warned_this_button && prompted == false) warned_this_button = false;

  switch (phase) {
    case PHASE_WAIT_RELEASE:
      if (scan_all_released()) {
        phase = PHASE_WAIT_PRESS;
      }
      break;

    case PHASE_WAIT_PRESS: {
      uint8_t p = scan_first_pressed(btn_pin, btn_idx);
      if (p != 255) {
        candidate = p;
        phase_t0  = millis();
        phase     = PHASE_DEBOUNCE;
      }
      break;
    }

    case PHASE_DEBOUNCE: {
      uint8_t p = scan_first_pressed(btn_pin, btn_idx);
      if (p != candidate) {
        // released or different pin pressed - re-scan
        phase = PHASE_WAIT_PRESS;
        candidate = 255;
        break;
      }
      if ((millis() - phase_t0) >= 30) {
        // 30ms stable - record it
        btn_pin[btn_idx] = candidate;
        Serial.print(F("   [ok] "));
        Serial.print(btn_long_label(btn_idx));
        Serial.print(F(" = pin "));
        Serial.println(candidate);
        // Apply to live BUTTONS table so subsequent steps work.
        buttons_set_pin(btn_idx, candidate);
        btn_idx++;
        prompted = false;
      }
      break;
    }
    default: break;
  }
}

static void on_battery_read() {
  static uint32_t batt_last_print = 0;
  static uint16_t batt_raw_min    = 0xFFFF;
  static uint16_t batt_raw_max    = 0;
  static uint16_t batt_sample_n   = 0;

  if (!prompted) {
    print_header("STEP 3 of 6: BATTERY READ");
    Serial.println(F("BATTERY: live monitor. Each line shows raw ADC, pin voltage,"));
    Serial.println(F("pack voltage, and the running min/max raw spread."));
    Serial.println(F("A stable connection should hold raw spread under ~5 counts."));
    Serial.println(F("Press 'r' to reset min/max mid-session, Enter to exit."));
    prompted = true;
    batt_last_print = 0;
    batt_raw_min    = 0xFFFF;
    batt_raw_max    = 0;
    batt_sample_n   = 0;
  }

  // Mid-session reset.
  if (last_serial == 'r' || last_serial == 'R') {
    batt_raw_min  = 0xFFFF;
    batt_raw_max  = 0;
    batt_sample_n = 0;
    consume_input();
    Serial.println(F("  [spread reset]"));
  }

  uint32_t now = millis();
  if ((now - batt_last_print) >= 250) {
    batt_last_print = now;
    uint16_t raw = battery_read_raw();
    if (raw < batt_raw_min) batt_raw_min = raw;
    if (raw > batt_raw_max) batt_raw_max = raw;
    batt_sample_n++;
    float v_pin  = ((float)raw / ADC_MAX) * ADC_REF_V;
    float v_pack = v_pin * (BATT_DIV_HIGH + BATT_DIV_LOW) / BATT_DIV_LOW * BATT_CAL_SCALE;
    Serial.print(F("  n=")); Serial.print(batt_sample_n);
    Serial.print(F(" raw=")); Serial.print(raw);
    Serial.print(F(" pin=")); Serial.print(v_pin, 3);
    Serial.print(F("V pack=")); Serial.print(v_pack, 2);
    Serial.print(F("V | spread="));
    Serial.print(batt_raw_max - batt_raw_min);
    Serial.print(F(" (min=")); Serial.print(batt_raw_min);
    Serial.print(F(" max=")); Serial.print(batt_raw_max);
    Serial.println(')');
  }

  if (got_enter()) {
    consume_input();
    Serial.print(F("[done] final raw spread: "));
    Serial.print(batt_raw_max - batt_raw_min);
    Serial.print(F(" counts over "));
    Serial.print(batt_sample_n);
    Serial.println(F(" samples"));
    return_to_menu_or_advance(WIZ_STICK_MAP_INTRO);
  }
}

// ---- Stick mapping ----
// Read raw values from all 4 analog stick pins.
static int16_t read_axis_raw(uint8_t pin) { return analogRead(pin); }

// Returns the analog pin (from the 4 configured) whose value deviates most
// from its center beyond `threshold`. Sign returned via `out_delta`.
// Excludes pins already assigned (in `used[]`).
static uint8_t find_moving_axis(int16_t threshold, const uint8_t* used, uint8_t used_n,
                                int16_t* out_delta) {
  const uint8_t pins[4] = { STICK_L_X, STICK_L_Y, STICK_R_X, STICK_R_Y };
  int16_t best_delta = 0;
  uint8_t best_pin   = 255;
  for (uint8_t i = 0; i < 4; i++) {
    bool skip = false;
    for (uint8_t j = 0; j < used_n; j++) if (used[j] == pins[i]) { skip = true; break; }
    if (skip) continue;
    int16_t d = (int16_t)read_axis_raw(pins[i]) - stick_centers[i];
    if (abs(d) > abs(best_delta) && abs(d) > threshold) {
      best_delta = d;
      best_pin   = pins[i];
    }
  }
  *out_delta = best_delta;
  return best_pin;
}

static void on_stick_map_intro() {
  if (!prompted) {
    print_header("STEP 4 of 6: STICK MAPPING");
    Serial.println(F("I'll have you push each stick in 4 directions so I can figure"));
    Serial.println(F("out which Teensy pin is which axis, and whether it's inverted."));
    Serial.println();
    Serial.println(F("First: release both sticks completely so I can sample centers."));
    prompt("With sticks released, press Enter.");
    prompted = true;
  }
  if (got_enter()) {
    // Sample centers for all 4 axes
    const uint8_t pins[4] = { STICK_L_X, STICK_L_Y, STICK_R_X, STICK_R_Y };
    for (uint8_t i = 0; i < 4; i++) {
      int32_t sum = 0;
      for (uint8_t s = 0; s < 64; s++) { sum += analogRead(pins[i]); delayMicroseconds(200); }
      stick_centers[i] = sum / 64;
    }
    Serial.print(F("   centers: "));
    for (uint8_t i = 0; i < 4; i++) {
      Serial.print(F("pin")); Serial.print(pins[i]);
      Serial.print('='); Serial.print(stick_centers[i]);
      Serial.print(' ');
    }
    Serial.println();
    consume_input();
    step = WIZ_STICK_MAP_LX;
    prompted = false;
  }
}

// Returns true if every unused axis is within ±REST_TOL counts of its sampled center.
static bool unused_axes_at_rest(const uint8_t* used, uint8_t used_n, int16_t tol) {
  const uint8_t pins[4] = { STICK_L_X, STICK_L_Y, STICK_R_X, STICK_R_Y };
  for (uint8_t i = 0; i < 4; i++) {
    bool skip = false;
    for (uint8_t j = 0; j < used_n; j++) if (used[j] == pins[i]) { skip = true; break; }
    if (skip) continue;
    int16_t d = (int16_t)read_axis_raw(pins[i]) - stick_centers[i];
    if (abs(d) > tol) return false;
  }
  return true;
}

// Generic helper for the four mapping states. Requires:
//   1. All unused axes to sit at rest for REST_HOLD_MS before a press is accepted
//      (avoids triggering on residual deflection from the previous step or a
//      stick that wasn't fully centered when "centers" was sampled).
//   2. A single dominant pin to stay deflected past the threshold for HOLD_MS
//      (avoids triggering on transient noise or stick wobble).
static bool do_stick_map_step(const char* direction_prompt,
                              StickAxisMap* target,
                              const uint8_t* used, uint8_t used_n,
                              bool positive_is_correct) {
  static enum { SM_REST, SM_PRESS, SM_CONFIRM } phase = SM_REST;
  static uint32_t phase_t0    = 0;
  static uint32_t hint_last   = 0;
  static uint8_t  candidate   = 255;
  static int16_t  cand_delta  = 0;

  const int16_t REST_TOL     = 40;   // counts: how close to center counts as "at rest"
  const uint16_t REST_HOLD_MS = 300; // must be at rest this long before accepting press
  const int16_t PRESS_THRESH = 120;  // counts past center to count as a press
  const int16_t CONFIRM_TOL  = 80;   // counts past center to still consider the press held
  const uint16_t HOLD_MS     = 150;  // press must persist this long before committing

  if (!prompted) {
    Serial.println();
    prompt(direction_prompt);
    prompted   = true;
    phase      = SM_REST;
    phase_t0   = millis();
    hint_last  = 0;
    candidate  = 255;
    cand_delta = 0;
  }

  uint32_t now = millis();

  switch (phase) {
    case SM_REST: {
      bool at_rest = unused_axes_at_rest(used, used_n, REST_TOL);
      if (!at_rest) {
        phase_t0 = now;  // restart rest timer
        if ((now - hint_last) >= 1000) {
          hint_last = now;
          Serial.println(F("   ...waiting for sticks to settle at center..."));
        }
      } else if ((now - phase_t0) >= REST_HOLD_MS) {
        phase = SM_PRESS;
      }
      return false;
    }

    case SM_PRESS: {
      int16_t delta = 0;
      uint8_t p = find_moving_axis(PRESS_THRESH, used, used_n, &delta);
      if (p == 255) return false;
      candidate  = p;
      cand_delta = delta;
      phase_t0   = now;
      phase      = SM_CONFIRM;
      return false;
    }

    case SM_CONFIRM: {
      int16_t delta = 0;
      uint8_t p = find_moving_axis(CONFIRM_TOL, used, used_n, &delta);
      if (p != candidate) {
        // Released or a different axis took over -- re-arm.
        phase = SM_PRESS;
        return false;
      }
      // Track the largest-magnitude delta we saw during the hold for direction.
      if (abs(delta) > abs(cand_delta)) cand_delta = delta;
      if ((now - phase_t0) < HOLD_MS) return false;
      target->pin    = candidate;
      target->invert = (cand_delta < 0) ^ !positive_is_correct;
      Serial.print(F("   [ok] direction -> pin ")); Serial.print(candidate);
      Serial.print(F(" (raw delta=")); Serial.print(cand_delta);
      Serial.println(target->invert ? F(", INVERT)") : F(", normal)"));
      prompted = false;
      return true;
    }
  }
  return false;
}

static void on_stick_map_lx() {
  uint8_t used[] = { 0, 0, 0, 0 }; uint8_t n = 0;
  // none assigned yet
  if (do_stick_map_step("Push LEFT stick to the RIGHT, then release.",
                        &stick_lx, used, n, true)) {
    sticks_set_pin(SAX_L_X, stick_lx.pin);
    step = WIZ_STICK_MAP_LY;
  }
}

static void on_stick_map_ly() {
  uint8_t used[] = { stick_lx.pin, 0, 0, 0 }; uint8_t n = 1;
  if (do_stick_map_step("Push LEFT stick UP, then release.",
                        &stick_ly, used, n, true)) {
    sticks_set_pin(SAX_L_Y, stick_ly.pin);
    step = WIZ_STICK_MAP_RX;
  }
}

static void on_stick_map_rx() {
  uint8_t used[] = { stick_lx.pin, stick_ly.pin, 0, 0 }; uint8_t n = 2;
  if (do_stick_map_step("Push RIGHT stick to the RIGHT, then release.",
                        &stick_rx, used, n, true)) {
    sticks_set_pin(SAX_R_X, stick_rx.pin);
    step = WIZ_STICK_MAP_RY;
  }
}

static void on_stick_map_ry() {
  uint8_t used[] = { stick_lx.pin, stick_ly.pin, stick_rx.pin, 0 }; uint8_t n = 3;
  if (do_stick_map_step("Push RIGHT stick UP, then release.",
                        &stick_ry, used, n, true)) {
    sticks_set_pin(SAX_R_Y, stick_ry.pin);
    return_to_menu_or_advance(WIZ_STICK_CAL_HANDOFF);
  }
}

static void on_stick_cal_handoff() {
  if (!prompted) {
    print_header("STEP 5 of 6: STICK RANGE CALIBRATION");
    Serial.println(F("Now I'll run the standard calibration to learn each stick's"));
    Serial.println(F("range. You'll be prompted by the calibration state machine."));
    prompt("Press Enter to start calibration.");
    prompted = true;
  }
  if (got_enter()) {
    consume_input();
    sticks_start_calibration();
    step = WIZ_STICK_CAL_WAIT;
    prompted = false;
  }
}

static void on_stick_cal_wait() {
  if (!sticks_in_calibration()) {
    Serial.println(F("[ok] stick calibration complete."));
    return_to_menu_or_advance(WIZ_EXPORT);
  }
}

static void on_export() {
  if (!prompted) {
    print_header("STEP 6 of 6: EXPORT CONFIG");
    Serial.println();
    Serial.println(F("Copy everything between the BEGIN/END markers below into"));
    Serial.println(F("nintimdo_test/config.h, then re-upload."));
    Serial.println();
    Serial.println(F("// ===== BEGIN nintimdo wizard-generated config ====="));

    Serial.println(F("// --- Buttons (discovered) ---"));
    static const char* btn_define_names[BUTTON_COUNT] = {
      "BTN_PIN_DPAD_UP", "BTN_PIN_DPAD_DOWN", "BTN_PIN_DPAD_LEFT", "BTN_PIN_DPAD_RIGHT",
      "BTN_PIN_A", "BTN_PIN_B", "BTN_PIN_X", "BTN_PIN_Y",
      "BTN_PIN_START", "BTN_PIN_SELECT", "BTN_PIN_HOME",
      "BTN_PIN_L", "BTN_PIN_R",
      "BTN_PIN_VOL_UP", "BTN_PIN_VOL_DN",
    };
    for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
      Serial.print(F("#define "));
      Serial.print(btn_define_names[i]);
      Serial.print(' ');
      if (btn_pin[i] == 255 || btn_skipped[i]) {
        Serial.print(F("0  // (skipped/not discovered)"));
      } else {
        Serial.print(btn_pin[i]);
      }
      Serial.println();
    }

    Serial.println();
    Serial.println(F("// --- Sticks (discovered) ---"));
    Serial.print(F("// L_X -> pin ")); Serial.print(stick_lx.pin);
    Serial.println(stick_lx.invert ? F(" (INVERTED)") : F(""));
    Serial.print(F("// L_Y -> pin ")); Serial.print(stick_ly.pin);
    Serial.println(stick_ly.invert ? F(" (INVERTED)") : F(""));
    Serial.print(F("// R_X -> pin ")); Serial.print(stick_rx.pin);
    Serial.println(stick_rx.invert ? F(" (INVERTED)") : F(""));
    Serial.print(F("// R_Y -> pin ")); Serial.print(stick_ry.pin);
    Serial.println(stick_ry.invert ? F(" (INVERTED)") : F(""));
    Serial.println(F("// Update STICK_L_X / L_Y / R_X / R_Y in config.h to these pins"));
    Serial.println(F("// if they differ from the current assignments."));

    Serial.println();
    Serial.println(F("// --- Subsystem status ---"));
    Serial.print(F("// LED test: "));        Serial.println(led_test_passed ? F("PASS") : F("CHECK WIRING"));
    Serial.println(F("// ===== END nintimdo wizard-generated config ====="));
    Serial.println();
    // Also dump the stick calibration #defines from sticks.cpp
    sticks_print_defines();
    if (single_step) {
      prompt("Press Enter to return to the menu.");
    } else {
      prompt("Press Enter to exit the wizard and enter normal test loop.");
    }
    prompted = true;
  }
  if (got_enter()) {
    consume_input();
    // Resync buttons to the discovered pin set
    buttons_refresh();
    if (single_step) {
      single_step = false;
      step = WIZ_MENU;
      prompted = false;
    } else {
      active = false;
      Serial.println();
      Serial.println(F("[wizard complete - normal test loop running]"));
    }
  }
}

// ----------------------------------------------------------------------------
// Live scan diagnostic mode - can be entered from anywhere.
// ----------------------------------------------------------------------------
void wizard_enter_scan_mode() {
  if (scan_mode) return;
  scan_mode = true;
  // Set every viable pin to INPUT_PULLUP so we can sense them.
  for (uint8_t p = 0; p <= 41; p++) {
  //  if (p == 13 || p == 18 || p == 19) continue;  // skip onboard LED + I2C
    if (p == 24 || p == 25 || p == 40 || p == 41) continue;  // skip analog sticks
    if (p == 26) continue;  // skip battery
    bool is_led = false;
    for (uint8_t i = 0; i < 5; i++) if (p == LED_PINS_LIST[i]) { is_led = true; break; }
    if (is_led) continue;
    pinMode(p, INPUT_PULLUP);
  }
  scan_last_print = 0;
  scan_last_state[0] = scan_last_state[1] = 0;
  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F(" SCAN MODE - press buttons to see which pin goes LOW"));
  Serial.println(F(" Type END (then Enter) to exit."));
  Serial.println(F("==================================================="));
}

void wizard_exit_scan_mode() {
  if (!scan_mode) return;
  scan_mode = false;
  Serial.println(F("[scan mode exited]"));
}

bool wizard_in_scan_mode() { return scan_mode; }

static void scan_mode_update() {
  uint32_t now = millis();
  // Read current pin state into a 64-bit bitmap (pins 0..41 fit in 64 bits).
  uint32_t bm[2] = {0, 0};
  for (uint8_t p = 0; p <= 41; p++) {
    if (p == 24 || p == 25 || p == 40 || p == 41) continue;
    if (p == 26) continue;
    bool is_led = false;
    for (uint8_t i = 0; i < 5; i++) if (p == LED_PINS_LIST[i]) { is_led = true; break; }
    if (is_led) continue;
    if (digitalRead(p) == LOW) bm[p >> 5] |= (1UL << (p & 31));
  }
  // Print on change OR every 500ms.
  bool changed = (bm[0] != scan_last_state[0]) || (bm[1] != scan_last_state[1]);
  if (changed || (now - scan_last_print) >= 500) {
    Serial.print(F("LOW pins: "));
    bool any = false;
    for (uint8_t p = 0; p <= 41; p++) {
      if (bm[p >> 5] & (1UL << (p & 31))) {
        Serial.print(p); Serial.print(' ');
        any = true;
      }
    }
    if (!any) Serial.print(F("(none)"));
    Serial.println();
    scan_last_state[0] = bm[0];
    scan_last_state[1] = bm[1];
    scan_last_print = now;
  }
}

// ----------------------------------------------------------------------------
void wizard_update() {
  if (scan_mode) { scan_mode_update(); return; }
  if (!active) return;

  // Special SKIP-ALL handling: typed as 'SKIP-ALL\n' it sets sentinel 'X'.
  // Done in consume_serial path. Here we just dispatch on step.
  switch (step) {
    case WIZ_MENU:               on_menu();            break;
    case WIZ_LED_SWEEP:          on_led_sweep();       break;
    case WIZ_LED_CONFIRM:        on_led_confirm();     break;
    case WIZ_BTN_INTRO:          on_btn_intro();       break;
    case WIZ_BTN_DISCOVER:       on_btn_discover();    break;
    case WIZ_BATTERY_READ:       on_battery_read();    break;
    case WIZ_STICK_MAP_INTRO:    on_stick_map_intro(); break;
    case WIZ_STICK_MAP_LX:       on_stick_map_lx();    break;
    case WIZ_STICK_MAP_LY:       on_stick_map_ly();    break;
    case WIZ_STICK_MAP_RX:       on_stick_map_rx();    break;
    case WIZ_STICK_MAP_RY:       on_stick_map_ry();    break;
    case WIZ_STICK_CAL_HANDOFF:  on_stick_cal_handoff(); break;
    case WIZ_STICK_CAL_WAIT:     on_stick_cal_wait();  break;
    case WIZ_EXPORT:             on_export();          break;
    case WIZ_DONE:               active = false;       break;
  }
}
