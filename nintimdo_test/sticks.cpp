#include "sticks.h"

enum StickMode {
  ST_IDLE = 0,
  ST_CAL_CENTER,        // prompt + wait START -> sample 100 -> store centers
  ST_CAL_RANGE_L,       // track min/max while user spins LEFT stick, wait START
  ST_CAL_RANGE_R,       // same for RIGHT
  ST_VERIFY_L_UP,
  ST_VERIFY_L_RIGHT,
  ST_VERIFY_R_UP,
  ST_VERIFY_R_RIGHT,
  ST_DONE,
};

static StickMode mode = ST_IDLE;
static StickCal  cal;
static bool      prompted = false;   // print prompt only once per state
static bool      continue_signaled = false;  // set by sticks_signal_continue() on serial Enter

// Mutable so the wizard can apply discovered wiring at runtime.
// Initialized from config.h defaults in sticks_init().
static uint8_t   stick_pin[4];

static inline int16_t r_lx() { return analogRead(stick_pin[SAX_L_X]); }
static inline int16_t r_ly() { return analogRead(stick_pin[SAX_L_Y]); }
static inline int16_t r_rx() { return analogRead(stick_pin[SAX_R_X]); }
static inline int16_t r_ry() { return analogRead(stick_pin[SAX_R_Y]); }

// Map a raw axis to -100..+100 using cal data. Asymmetric scaling around center.
// Convention: UP and RIGHT produce positive output. Inversion flag flips sign.
static int16_t calibrate_axis(int16_t raw, int16_t center, int16_t mn, int16_t mx, bool invert) {
  int32_t delta = (int32_t)raw - (int32_t)center;
  if (invert) delta = -delta;
  if (delta == 0) return 0;
  int32_t out;
  if (delta > 0) {
    int32_t range = (int32_t)mx - (int32_t)center;
    if (range <= 0) return 0;
    out = (delta * 100) / range;
  } else {
    int32_t range = (int32_t)center - (int32_t)mn;
    if (range <= 0) return 0;
    out = (delta * 100) / range;  // delta negative -> out negative
  }
  if (out >  100) out =  100;
  if (out < -100) out = -100;
  if (out > -STICK_DEADZONE && out < STICK_DEADZONE) out = 0;
  return (int16_t)out;
}

static void print_axis(const char* label, int16_t v) {
  Serial.print(' ');
  Serial.print(label);
  Serial.print(':');
  if (v >= 0) Serial.print('+');
  Serial.print(v);
}

void sticks_init() {
  // Defaults make IDLE printouts harmless even before any calibration.
  cal.l_x_center = cal.l_y_center = 512;
  cal.r_x_center = cal.r_y_center = 512;
  cal.l_x_min = cal.l_y_min = cal.r_x_min = cal.r_y_min = 0;
  cal.l_x_max = cal.l_y_max = cal.r_x_max = cal.r_y_max = 1023;
  cal.l_x_invert = cal.l_y_invert = cal.r_x_invert = cal.r_y_invert = false;
  stick_pin[SAX_L_X] = STICK_L_X;
  stick_pin[SAX_L_Y] = STICK_L_Y;
  stick_pin[SAX_R_X] = STICK_R_X;
  stick_pin[SAX_R_Y] = STICK_R_Y;
  analogReadResolution(10);
}

void sticks_set_pin(uint8_t axis, uint8_t pin) {
  if (axis < 4) stick_pin[axis] = pin;
}

uint8_t sticks_get_pin(uint8_t axis) {
  return (axis < 4) ? stick_pin[axis] : 255;
}

bool sticks_in_calibration() { return mode != ST_IDLE; }

void sticks_start_calibration() {
  mode     = ST_CAL_CENTER;
  prompted = false;
  // Drop any stale Enter so the trigger keystroke doesn't auto-confirm step 1.
  continue_signaled = false;
}

void sticks_signal_continue() {
  if (mode != ST_IDLE) continue_signaled = true;
}

void sticks_print_live() {
  int16_t lx = calibrate_axis(r_lx(), cal.l_x_center, cal.l_x_min, cal.l_x_max, cal.l_x_invert);
  int16_t ly = calibrate_axis(r_ly(), cal.l_y_center, cal.l_y_min, cal.l_y_max, cal.l_y_invert);
  int16_t rx = calibrate_axis(r_rx(), cal.r_x_center, cal.r_x_min, cal.r_x_max, cal.r_x_invert);
  int16_t ry = calibrate_axis(r_ry(), cal.r_y_center, cal.r_y_min, cal.r_y_max, cal.r_y_invert);
  Serial.print(F("STICKS:"));
  print_axis("LX", lx);
  print_axis("LY", ly);
  print_axis("RX", rx);
  print_axis("RY", ry);
}

void sticks_print_defines() {
  Serial.println();
  Serial.println(F("// ========= Paste this into Phase 2 firmware ========="));
  Serial.print(F("#define L_X_CENTER ")); Serial.println(cal.l_x_center);
  Serial.print(F("#define L_X_MIN    ")); Serial.println(cal.l_x_min);
  Serial.print(F("#define L_X_MAX    ")); Serial.println(cal.l_x_max);
  Serial.print(F("#define L_X_INVERT ")); Serial.println(cal.l_x_invert ? F("true") : F("false"));
  Serial.print(F("#define L_Y_CENTER ")); Serial.println(cal.l_y_center);
  Serial.print(F("#define L_Y_MIN    ")); Serial.println(cal.l_y_min);
  Serial.print(F("#define L_Y_MAX    ")); Serial.println(cal.l_y_max);
  Serial.print(F("#define L_Y_INVERT ")); Serial.println(cal.l_y_invert ? F("true") : F("false"));
  Serial.print(F("#define R_X_CENTER ")); Serial.println(cal.r_x_center);
  Serial.print(F("#define R_X_MIN    ")); Serial.println(cal.r_x_min);
  Serial.print(F("#define R_X_MAX    ")); Serial.println(cal.r_x_max);
  Serial.print(F("#define R_X_INVERT ")); Serial.println(cal.r_x_invert ? F("true") : F("false"));
  Serial.print(F("#define R_Y_CENTER ")); Serial.println(cal.r_y_center);
  Serial.print(F("#define R_Y_MIN    ")); Serial.println(cal.r_y_min);
  Serial.print(F("#define R_Y_MAX    ")); Serial.println(cal.r_y_max);
  Serial.print(F("#define R_Y_INVERT ")); Serial.println(cal.r_y_invert ? F("true") : F("false"));
  Serial.print(F("#define DEADZONE   ")); Serial.println(STICK_DEADZONE);
  Serial.println(F("// ===================================================="));
  Serial.println();
}

// ----- state machine helpers -----

static bool wait_for_continue() {
  if (continue_signaled) { continue_signaled = false; return true; }
  return false;
}

static void track_min_max_left() {
  int16_t lx = r_lx(); int16_t ly = r_ly();
  if (lx < cal.l_x_min) cal.l_x_min = lx;
  if (lx > cal.l_x_max) cal.l_x_max = lx;
  if (ly < cal.l_y_min) cal.l_y_min = ly;
  if (ly > cal.l_y_max) cal.l_y_max = ly;
}

static void track_min_max_right() {
  int16_t rx = r_rx(); int16_t ry = r_ry();
  if (rx < cal.r_x_min) cal.r_x_min = rx;
  if (rx > cal.r_x_max) cal.r_x_max = rx;
  if (ry < cal.r_y_min) cal.r_y_min = ry;
  if (ry > cal.r_y_max) cal.r_y_max = ry;
}

// Two-phase verify: first wait for axis to recenter for 200ms, then for deflection.
// `armed` / `recenter_start` are caller-owned state, reset on entry to a verify step.
// Returns: 0 = waiting, +1 = deflected positive, -1 = deflected negative.
static int8_t verify_axis_step(int16_t raw, int16_t center, bool& armed, uint32_t& recenter_start) {
  int32_t d = (int32_t)raw - (int32_t)center;
  if (!armed) {
    if (labs(d) < (STICK_CAL_THRESH / 2)) {
      uint32_t now = millis();
      if (recenter_start == 0) recenter_start = now;
      if ((now - recenter_start) >= 200) armed = true;
    } else {
      recenter_start = 0;
    }
    return 0;
  }
  if (d >  STICK_CAL_THRESH) return  1;
  if (d < -STICK_CAL_THRESH) return -1;
  return 0;
}

void sticks_update() {
  switch (mode) {

    case ST_IDLE:
      return;

    case ST_CAL_CENTER: {
      if (!prompted) {
        Serial.println();
        Serial.println(F("CALIBRATION: Release both sticks (let them recenter),"));
        Serial.println(F("             then press Enter to sample both centers."));
        prompted = true;
      }
      if (wait_for_continue()) {
        int32_t sx_l = 0, sy_l = 0, sx_r = 0, sy_r = 0;
        for (uint16_t i = 0; i < STICK_CENTER_SAMPLES; i++) {
          sx_l += r_lx(); sy_l += r_ly();
          sx_r += r_rx(); sy_r += r_ry();
          delayMicroseconds(500);
        }
        cal.l_x_center = sx_l / STICK_CENTER_SAMPLES;
        cal.l_y_center = sy_l / STICK_CENTER_SAMPLES;
        cal.r_x_center = sx_r / STICK_CENTER_SAMPLES;
        cal.r_y_center = sy_r / STICK_CENTER_SAMPLES;
        Serial.print(F("CENTER L: X=")); Serial.print(cal.l_x_center);
        Serial.print(F(" Y="));          Serial.print(cal.l_y_center);
        Serial.print(F(" | CENTER R: X=")); Serial.print(cal.r_x_center);
        Serial.print(F(" Y="));          Serial.println(cal.r_y_center);

        // Seed min/max with center so first sample shrinks bounds correctly.
        cal.l_x_min = cal.l_x_max = cal.l_x_center;
        cal.l_y_min = cal.l_y_max = cal.l_y_center;
        cal.r_x_min = cal.r_x_max = cal.r_x_center;
        cal.r_y_min = cal.r_y_max = cal.r_y_center;

        mode = ST_CAL_RANGE_L;
        prompted = false;
      }
      return;
    }

    case ST_CAL_RANGE_L: {
      if (!prompted) {
        Serial.println(F("CALIBRATION: LEFT stick - push UP, then trace 3 full"));
        Serial.println(F("             CLOCKWISE circles staying pressed against the"));
        Serial.println(F("             outer edge, finishing back at UP. Press Enter."));
        prompted = true;
      }
      track_min_max_left();
      if (wait_for_continue()) {
        Serial.print(F("LEFT RANGE: X=["));
        Serial.print(cal.l_x_min); Serial.print(F(", "));
        Serial.print(cal.l_x_max); Serial.print(F("] Y=["));
        Serial.print(cal.l_y_min); Serial.print(F(", "));
        Serial.print(cal.l_y_max); Serial.println(']');
        int16_t l_x_span = cal.l_x_max - cal.l_x_min;
        int16_t l_y_span = cal.l_y_max - cal.l_y_min;
        if (l_x_span < 100 || l_y_span < 100) {
          Serial.println(F("[!] LEFT range looks tiny. Either the stick wasn't moved,"));
          Serial.println(F("    or the configured LEFT pins don't match your wiring."));
          Serial.println(F("    Re-run step 4 (Stick mapping) before calibration."));
        }
        mode = ST_CAL_RANGE_R;
        prompted = false;
      }
      return;
    }

    case ST_CAL_RANGE_R: {
      if (!prompted) {
        Serial.println(F("CALIBRATION: RIGHT stick - push UP, then trace 3 full"));
        Serial.println(F("             CLOCKWISE circles staying pressed against the"));
        Serial.println(F("             outer edge, finishing back at UP. Press Enter."));
        prompted = true;
      }
      track_min_max_right();
      if (wait_for_continue()) {
        Serial.print(F("RIGHT RANGE: X=["));
        Serial.print(cal.r_x_min); Serial.print(F(", "));
        Serial.print(cal.r_x_max); Serial.print(F("] Y=["));
        Serial.print(cal.r_y_min); Serial.print(F(", "));
        Serial.print(cal.r_y_max); Serial.println(']');
        int16_t r_x_span = cal.r_x_max - cal.r_x_min;
        int16_t r_y_span = cal.r_y_max - cal.r_y_min;
        if (r_x_span < 100 || r_y_span < 100) {
          Serial.println(F("[!] RIGHT range looks tiny. Either the stick wasn't moved,"));
          Serial.println(F("    or the configured RIGHT pins don't match your wiring."));
          Serial.println(F("    Re-run step 4 (Stick mapping) before calibration."));
        }
        mode = ST_VERIFY_L_UP;
        prompted = false;
      }
      return;
    }

    case ST_VERIFY_L_UP: {
      static bool armed = false; static uint32_t recenter = 0;
      if (!prompted) {
        Serial.println(F("VERIFICATION: Release stick, then push LEFT stick UP"));
        prompted = true;
        armed = false; recenter = 0;
      }
      int8_t r = verify_axis_step(r_ly(), cal.l_y_center, armed, recenter);
      if (r != 0) {
        // Convention: UP yields positive output. If raw decreased on UP, invert.
        cal.l_y_invert = (r < 0);
        Serial.print(F("L_Y: UP -> raw "));
        Serial.print(r > 0 ? F("increased") : F("decreased"));
        Serial.println(cal.l_y_invert ? F(" => INVERTED (will flip)") : F(" (normal)"));
        mode = ST_VERIFY_L_RIGHT;
        prompted = false;
      }
      return;
    }

    case ST_VERIFY_L_RIGHT: {
      static bool armed = false; static uint32_t recenter = 0;
      if (!prompted) {
        Serial.println(F("VERIFICATION: Release stick, then push LEFT stick RIGHT"));
        prompted = true;
        armed = false; recenter = 0;
      }
      int8_t r = verify_axis_step(r_lx(), cal.l_x_center, armed, recenter);
      if (r != 0) {
        cal.l_x_invert = (r < 0);
        Serial.print(F("L_X: RIGHT -> raw "));
        Serial.print(r > 0 ? F("increased") : F("decreased"));
        Serial.println(cal.l_x_invert ? F(" => INVERTED (will flip)") : F(" (normal)"));
        mode = ST_VERIFY_R_UP;
        prompted = false;
      }
      return;
    }

    case ST_VERIFY_R_UP: {
      static bool armed = false; static uint32_t recenter = 0;
      if (!prompted) {
        Serial.println(F("VERIFICATION: Release stick, then push RIGHT stick UP"));
        prompted = true;
        armed = false; recenter = 0;
      }
      int8_t r = verify_axis_step(r_ry(), cal.r_y_center, armed, recenter);
      if (r != 0) {
        cal.r_y_invert = (r < 0);
        Serial.print(F("R_Y: UP -> raw "));
        Serial.print(r > 0 ? F("increased") : F("decreased"));
        Serial.println(cal.r_y_invert ? F(" => INVERTED (will flip)") : F(" (normal)"));
        mode = ST_VERIFY_R_RIGHT;
        prompted = false;
      }
      return;
    }

    case ST_VERIFY_R_RIGHT: {
      static bool armed = false; static uint32_t recenter = 0;
      if (!prompted) {
        Serial.println(F("VERIFICATION: Release stick, then push RIGHT stick RIGHT"));
        prompted = true;
        armed = false; recenter = 0;
      }
      int8_t r = verify_axis_step(r_rx(), cal.r_x_center, armed, recenter);
      if (r != 0) {
        cal.r_x_invert = (r < 0);
        Serial.print(F("R_X: RIGHT -> raw "));
        Serial.print(r > 0 ? F("increased") : F("decreased"));
        Serial.println(cal.r_x_invert ? F(" => INVERTED (will flip)") : F(" (normal)"));

        Serial.println();
        Serial.println(F("AXIS CONFIG:"));
        Serial.print(F("  L_X: ")); Serial.println(cal.l_x_invert ? F("INVERTED") : F("normal"));
        Serial.print(F("  L_Y: ")); Serial.println(cal.l_y_invert ? F("INVERTED") : F("normal"));
        Serial.print(F("  R_X: ")); Serial.println(cal.r_x_invert ? F("INVERTED") : F("normal"));
        Serial.print(F("  R_Y: ")); Serial.println(cal.r_y_invert ? F("INVERTED") : F("normal"));
        Serial.println();
        Serial.println(F("Live values now reflect calibration. Press Enter to export #defines."));
        mode = ST_DONE;
        prompted = false;
      }
      return;
    }

    case ST_DONE: {
      if (wait_for_continue()) {
        sticks_print_defines();
        mode = ST_IDLE;
      }
      return;
    }
  }
}
