#include "battery.h"

// 2S LiPo discharge curve, voltage descending.
struct BattPoint { float volts; uint8_t percent; };
static const BattPoint BATT_CURVE[] = {
  { 8.40f, 100 },
  { 8.20f,  90 },
  { 7.90f,  75 },
  { 7.60f,  55 },
  { 7.40f,  35 },
  { 7.20f,  20 },
  { 7.00f,  10 },
  { 6.60f,   5 },
  { 6.00f,   0 },
};
static const uint8_t BATT_CURVE_LEN = sizeof(BATT_CURVE) / sizeof(BATT_CURVE[0]);

void battery_init() {
  // analogRead*() are configured in sticks_init() but harmless to set again.
  analogReadResolution(10);
}

static uint16_t read_raw() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < BATT_SAMPLES; i++) sum += analogRead(BATT_ADC);
  return (uint16_t)(sum / BATT_SAMPLES);
}

float battery_read_voltage() {
  uint16_t raw = read_raw();
  float vAdc = ((float)raw / ADC_MAX) * ADC_REF_V;
  return vAdc * (BATT_DIV_HIGH + BATT_DIV_LOW) / BATT_DIV_LOW * BATT_CAL_SCALE;
}

uint8_t battery_voltage_to_percent(float v) {
  if (v >= BATT_CURVE[0].volts)                  return 100;
  if (v <= BATT_CURVE[BATT_CURVE_LEN - 1].volts) return 0;
  for (uint8_t i = 0; i < BATT_CURVE_LEN - 1; i++) {
    float vHi = BATT_CURVE[i].volts;
    float vLo = BATT_CURVE[i + 1].volts;
    if (v <= vHi && v >= vLo) {
      float pHi = BATT_CURVE[i].percent;
      float pLo = BATT_CURVE[i + 1].percent;
      float frac = (v - vLo) / (vHi - vLo);
      float p = pLo + frac * (pHi - pLo);
      if (p < 0)   p = 0;
      if (p > 100) p = 100;
      return (uint8_t)(p + 0.5f);
    }
  }
  return 0;
}
