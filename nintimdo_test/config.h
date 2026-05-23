#ifndef NINTIMDO_CONFIG_H
#define NINTIMDO_CONFIG_H

#include <Arduino.h>

// ============================================================================
// Nintimdo RP v2 - Phase 1 Test Firmware
// All pin assignments and tunables live here. Re-map any pin in one place.
// Defaults target Teensy 4.1.
// ============================================================================

// === BUTTONS (digital, INPUT_PULLUP, active LOW) ===
// These are STARTING defaults. Run the wizard ("WIZ" at startup) and it will
// discover your actual button-to-pin mapping by asking you to press each one,
// then print a fresh block you can paste in here.
// ===== BEGIN nintimdo wizard-generated config =====
// --- Buttons (discovered) ---
#define BTN_PIN_DPAD_UP 18
#define BTN_PIN_DPAD_DOWN 21
#define BTN_PIN_DPAD_LEFT 19
#define BTN_PIN_DPAD_RIGHT 20
#define BTN_PIN_A 2
#define BTN_PIN_B 5
#define BTN_PIN_X 3
#define BTN_PIN_Y 4
#define BTN_PIN_START 22
#define BTN_PIN_SELECT 17
#define BTN_PIN_HOME 6
#define BTN_PIN_L 16
#define BTN_PIN_R 8
#define BTN_PIN_VOL_UP 7
#define BTN_PIN_VOL_DN 15


// --- Sticks (discovered) ---
// L_X -> pin 41
// L_Y -> pin 40
// R_X -> pin 24
// R_Y -> pin 25
// Update STICK_L_X / L_Y / R_X / R_Y in config.h to these pins
// if they differ from the current assignments.

// --- Subsystem status ---
// LED test: PASS
// CHRG seen LOW: NO
// ===== END nintimdo wizard-generated config =====


// ========= Paste this into Phase 2 firmware =========
#define L_X_CENTER 531
#define L_X_MIN    129
#define L_X_MAX    812
#define L_X_INVERT false
#define L_Y_CENTER 496
#define L_Y_MIN    107
#define L_Y_MAX    829
#define L_Y_INVERT false
#define R_X_CENTER 498
#define R_X_MIN    147
#define R_X_MAX    781
#define R_X_INVERT false
#define R_Y_CENTER 484
#define R_Y_MIN    105
#define R_Y_MAX    792
#define R_Y_INVERT false
#define DEADZONE   5
// ====================================================


// === ANALOG (Teensy 4.1 ADC is 10-bit by default: 0..1023) ===
// User-specified wiring: sticks on pins 24, 25, 40, 41; battery on 26.
// The wizard discovers which axis (X vs Y, inversion) is which.
#define STICK_L_X          41  // pin 24
#define STICK_L_Y          40  // pin 25
#define STICK_R_X          24  // pin 40
#define STICK_R_Y          25  // pin 41
#define BATT_ADC           26  // pin 26 - voltage divider midpoint

// === LEDs (digital output via 220R series resistor) ===
// User-specified wiring: 9, 10, 11, 12, 14 (moved from 13 because pin 13 has
// the on-board orange LED on Teensy 4.1).
#define LED_1              9   // Red    - 0..20%
#define LED_2              10  // Yellow - 20..40%
#define LED_3              11  // Yellow - 40..60%
#define LED_4              12  // Blue   - 60..80%
#define LED_5              27  // Blue   - 80..100%

// === I2C (MPU-6050) ===
// Uses default Wire / I2C0: SDA = 18, SCL = 19.
// MPU-6050 I2C address (AD0 -> GND).
#define MPU_I2C_ADDR       0x68

// ============================================================================
// Tunables
// ============================================================================
#define BATT_DIV_HIGH      10000.0f   // upper resistor (ohms)
#define BATT_DIV_LOW       4700.0f    // lower resistor (ohms)
#define ADC_REF_V          3.3f
#define ADC_MAX            1023.0f
#define BATT_SAMPLES       16         // averaging samples per battery read

// Empirical trim for ADC reference / divider tolerance. Usually within a few
// percent of 1.0 once analogReadAveraging() is on. To tune: set to 1.0, note
// the firmware-reported voltage V_fw and your multimeter reading V_mm at the
// pack, then set BATT_CAL_SCALE = V_mm / V_fw.
#define BATT_CAL_SCALE     1.109f

#define DEBOUNCE_MS        5          // button debounce window
#define LOOP_PRINT_MS      100        // 10 Hz combined status line
#define BATT_UPDATE_MS     1000       // 1 Hz battery / LED refresh
#define MPU_PRINT_MS       100        // 10 Hz MPU print

#define STICK_DEADZONE     5          // +-5 on -100..+100 scale
#define STICK_CAL_THRESH   100        // raw units past center to count as "moved"
#define STICK_CENTER_SAMPLES 100      // samples averaged at center calibration

#define SERIAL_BAUD        115200

// ============================================================================
// Button table
// ============================================================================
enum ButtonId {
  BID_DPAD_UP = 0,
  BID_DPAD_DOWN,
  BID_DPAD_LEFT,
  BID_DPAD_RIGHT,
  BID_A,
  BID_B,
  BID_X,
  BID_Y,
  BID_START,
  BID_SELECT,
  BID_HOME,
  BID_L,
  BID_R,
  BID_VOL_UP,
  BID_VOL_DN,
  BUTTON_COUNT
};

struct ButtonDef {
  uint8_t     pin;
  const char* shortLabel;  // used in the BTNS: U:0 D:0 ... summary line
  const char* longLabel;   // used in PRESSED: / RELEASED: events
};

// Mutable so the wizard can remap pins at runtime.
extern ButtonDef BUTTONS[BUTTON_COUNT];

#endif // NINTIMDO_CONFIG_H
