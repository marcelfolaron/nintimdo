#include "sticks.h"

void sticks_init() {
  analogReadResolution(10);
  analogReadAveraging(8);  // light averaging - keeps the read fast for 1kHz loop
}

// Map a single raw ADC value to 0..1023 around 512, using asymmetric scaling
// from the calibrated center to min (negative side) and max (positive side),
// honoring inversion and a small raw deadzone around the center.
static uint16_t apply_axis(int16_t raw, int16_t center, int16_t mn, int16_t mx, bool invert) {
  int32_t delta = (int32_t)raw - (int32_t)center;
  if (invert) delta = -delta;
  if (delta > -STICK_DEADZONE_RAW && delta < STICK_DEADZONE_RAW) return 512;

  int32_t out;
  if (delta > 0) {
    int32_t range = (int32_t)mx - (int32_t)center;
    if (range <= 0) return 512;
    out = 512 + (delta * 511) / range;
  } else {
    int32_t range = (int32_t)center - (int32_t)mn;
    if (range <= 0) return 512;
    out = 512 + (delta * 512) / range;  // delta negative -> out below 512
  }
  if (out < 0)    out = 0;
  if (out > 1023) out = 1023;
  return (uint16_t)out;
}

void sticks_read(uint16_t* lx, uint16_t* ly, uint16_t* rx, uint16_t* ry) {
  int16_t raw_lx = analogRead(STICK_L_X);
  int16_t raw_ly = analogRead(STICK_L_Y);
  int16_t raw_rx = analogRead(STICK_R_X);
  int16_t raw_ry = analogRead(STICK_R_Y);

  *lx = apply_axis(raw_lx, L_X_CENTER, L_X_MIN, L_X_MAX, L_X_INVERT);
  *ly = apply_axis(raw_ly, L_Y_CENTER, L_Y_MIN, L_Y_MAX, L_Y_INVERT);
  *rx = apply_axis(raw_rx, R_X_CENTER, R_X_MIN, R_X_MAX, R_X_INVERT);
  *ry = apply_axis(raw_ry, R_Y_CENTER, R_Y_MIN, R_Y_MAX, R_Y_INVERT);
}
