#ifndef NINTIMDO_CONTROLLER_CONFIG_H
#define NINTIMDO_CONTROLLER_CONFIG_H

#include <Arduino.h>

// ============================================================================
// Nintimdo RP v2 - Phase 2 Controller Firmware
//
// Pin assignments + calibration values discovered by the Phase 1 wizard.
// Re-run the wizard and update this file if hardware changes.
// ============================================================================

// === BUTTONS (digital, INPUT_PULLUP, active LOW) ===
#define BTN_PIN_DPAD_UP    18
#define BTN_PIN_DPAD_DOWN  21
#define BTN_PIN_DPAD_LEFT  19
#define BTN_PIN_DPAD_RIGHT 20
#define BTN_PIN_A          2
#define BTN_PIN_B          5
#define BTN_PIN_X          3
#define BTN_PIN_Y          4
#define BTN_PIN_START      22
#define BTN_PIN_SELECT     17
#define BTN_PIN_HOME       6
#define BTN_PIN_L          16
#define BTN_PIN_R          8
#define BTN_PIN_VOL_UP     7
#define BTN_PIN_VOL_DN     15

// === ANALOG STICKS ===
// Pin numbers discovered by the wizard's stick mapping step.
#define STICK_L_X          41
#define STICK_L_Y          40
#define STICK_R_X          24
#define STICK_R_Y          25

// === BATTERY ADC ===
#define BATT_ADC           26

// === LEDs (battery gauge) ===
#define LED_1              9   // 0-20%
#define LED_2              10  // 20-40%
#define LED_3              11  // 40-60%
#define LED_4              12  // 60-80%
#define LED_5              27  // 80-100%

// ============================================================================
// Stick calibration - paste in fresh values from the wizard's export step.
// ============================================================================
#define L_X_CENTER         531
#define L_X_MIN            129
#define L_X_MAX            812
#define L_X_INVERT         false
#define L_Y_CENTER         496
#define L_Y_MIN            107
#define L_Y_MAX            829
#define L_Y_INVERT         false
#define R_X_CENTER         498
#define R_X_MIN            147
#define R_X_MAX            781
#define R_X_INVERT         false
#define R_Y_CENTER         484
#define R_Y_MIN            105
#define R_Y_MAX            792
#define R_Y_INVERT         false

// Deadzone in raw counts (centered region treated as zero).
// Tightens "stick at rest = no drift" behavior. ~3-5% of total range is typical.
#define STICK_DEADZONE_RAW 20

// ============================================================================
// Battery
// ============================================================================
#define BATT_DIV_HIGH      10000.0f
#define BATT_DIV_LOW       4700.0f
#define ADC_REF_V          3.3f
#define ADC_MAX            1023.0f
#define BATT_SAMPLES       16
#define BATT_CAL_SCALE     1.109f   // empirical trim from Phase 1 wizard

// ============================================================================
// Tunables
// ============================================================================
#define DEBOUNCE_MS        5         // button debounce window
#define BATT_UPDATE_MS     1000      // 1 Hz battery / LED refresh
#define HID_POLL_MS        1         // 1 ms = 1000 Hz USB report rate
#define VOL_REPEAT_INITIAL_MS 400    // hold delay before volume keys start auto-repeating
#define VOL_REPEAT_RATE_MS    120    // repeat interval while held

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
  uint8_t pin;
  const char* label;
};

extern const ButtonDef BUTTONS[BUTTON_COUNT];

// ============================================================================
// HID joystick button mapping (1-indexed, matches Teensy Joystick library).
// Standard 8BitDo / Xbox-style layout for RetroPie.
// ============================================================================
#define HID_BTN_A      1
#define HID_BTN_B      2
#define HID_BTN_X      3
#define HID_BTN_Y      4
#define HID_BTN_L      5
#define HID_BTN_R      6
#define HID_BTN_SELECT 7
#define HID_BTN_START  8
#define HID_BTN_HOME   9

#endif
