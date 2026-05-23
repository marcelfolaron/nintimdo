// ============================================================================
// Nintimdo RP v2 - Phase 1 Test & Calibration Firmware
//
// Board:    Teensy 4.1
// USB Type: Serial   (Phase 2 will switch to Serial + Keyboard + Mouse + Joystick)
// CPU:      600 MHz
// Optimize: Faster
//
// Pin assignments live in config.h - re-map there if your wiring differs.
// Open Serial Monitor at 115200 baud.
//
// Serial commands:
//   CAL   - start stick calibration state machine
//   SCAN  - enter live pin diagnostic mode (END to exit)
//
// During stick calibration, press Enter to advance each step.
// ============================================================================

#include "config.h"
#include "buttons.h"
#include "battery.h"
#include "leds.h"
#include "sticks.h"
#include "mpu6050.h"
#include "wizard.h"

static uint32_t last_print_ms = 0;
static uint32_t last_batt_ms  = 0;
static uint32_t last_mpu_ms   = 0;

static uint8_t cached_pct = 0;

// ---- serial command line buffer ----
static char    cmdBuf[16];
static uint8_t cmdLen = 0;

static void run_command(const char* cmd) {
  if (cmd[0] == 0) {
    // Bare Enter while stick calibration is running: advance the state machine.
    if (sticks_in_calibration()) sticks_signal_continue();
    return;
  }
  if (strcasecmp(cmd, "SCAN") == 0) { wizard_enter_scan_mode(); return; }
  if (strcasecmp(cmd, "END")  == 0) { wizard_exit_scan_mode();  return; }
  if (strcasecmp(cmd, "CAL") == 0) {
    sticks_start_calibration();
    return;
  }
  Serial.print(F("UNKNOWN COMMAND: "));
  Serial.println(cmd);
}

static void read_serial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (wizard_is_active()) {
      // Feed every byte to the wizard. Also collect into cmdBuf so we can
      // detect the SKIP-ALL multi-char escape hatch.
      wizard_consume_serial(c);
      if (c == '\r') continue;
      if (c == '\n') {
        cmdBuf[cmdLen] = 0;
        if (strcasecmp(cmdBuf, "SKIP-ALL") == 0) {
          wizard_consume_serial('X');  // sentinel
        } else if (strcasecmp(cmdBuf, "SCAN") == 0) {
          wizard_enter_scan_mode();
        } else if (strcasecmp(cmdBuf, "END") == 0) {
          wizard_exit_scan_mode();
        }
        // Enter inside the wizard also advances the stick calibration state
        // machine when it's running (the wizard's handoff already kicked it off).
        if (sticks_in_calibration()) sticks_signal_continue();
        cmdLen = 0;
      } else if (cmdLen < (sizeof(cmdBuf) - 1)) {
        cmdBuf[cmdLen++] = c;
      } else {
        cmdLen = 0;
      }
      continue;
    }
    if (c == '\r') continue;
    if (c == '\n') {
      cmdBuf[cmdLen] = 0;
      run_command(cmdBuf);
      cmdLen = 0;
      continue;
    }
    if (cmdLen < (sizeof(cmdBuf) - 1)) {
      cmdBuf[cmdLen++] = c;
    } else {
      // Overflow - discard line.
      cmdLen = 0;
    }
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  uint32_t serialWaitStart = millis();
  while (!Serial && (millis() - serialWaitStart) < 1500) { /* wait briefly for host */ }

  Serial.println();
  Serial.println(F("==================================================="));
  Serial.println(F(" Nintimdo RP v2 - Phase 1 Test Firmware"));
  Serial.println(F("==================================================="));

  buttons_init();
  battery_init();
  leds_init();
  sticks_init();
  mpu_init();
  wizard_init();

  // Prime battery cache so LED gauge isn't blank on first frame.
  float v = battery_read_voltage();
  cached_pct = battery_voltage_to_percent(v);
  leds_update(cached_pct);

  last_print_ms = millis();
  last_batt_ms  = millis();
  last_mpu_ms   = millis();
}

void loop() {
  uint32_t now = millis();

  // 1. Serial input (routed to wizard while it's active, else to commands)
  read_serial();

  // 2. Buttons - run every loop while NOT in wizard mode. The wizard uses
  //    direct digitalRead() scanning so the BUTTONS table doesn't get queried
  //    against the (possibly-still-default) pins during discovery.
  if (!wizard_is_active()) {
    buttons_update();

    // Stick state machine
    sticks_update();
  } else {
    // Drive wizard
    wizard_update();
    // Stick calibration is still driven via sticks_update() when wizard delegates.
    sticks_update();
  }

  // 3. 1 Hz battery + LED refresh - skip while wizard owns the LEDs.
  if ((now - last_batt_ms) >= BATT_UPDATE_MS) {
    last_batt_ms = now;
    float v = battery_read_voltage();
    cached_pct = battery_voltage_to_percent(v);
  }
  if (!wizard_is_active()) {
    leds_update(cached_pct);
  }

  // 4. 10 Hz combined status line + change events (suppressed during wizard)
  if (!wizard_is_active() && (now - last_print_ms) >= LOOP_PRINT_MS) {
    last_print_ms = now;
    buttons_emit_change_events();
    buttons_print_summary();
    Serial.print(F(" | "));
    sticks_print_live();
    Serial.print(F(" | "));
    battery_print_status();
    Serial.println();
  }

  // 5. 10 Hz MPU print (decoupled so it can be silenced if absent)
  if (!wizard_is_active() && mpu_is_present() && (now - last_mpu_ms) >= MPU_PRINT_MS) {
    last_mpu_ms = now;
    mpu_read();
    mpu_print();
  }
}
