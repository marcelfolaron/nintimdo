# Nintimdo RP v2 — Phase 1 Test Firmware

Standalone Arduino sketch for verifying every input and output on the Teensy 4.1
before building the production HID gamepad firmware (Phase 2). All output is
plain `Serial.println()` to the Arduino Serial Monitor.

## Build settings

In the Arduino IDE:

- **Board:** Teensy 4.1
- **USB Type:** Serial *(Phase 1 only — Phase 2 will switch to "Serial + Keyboard + Mouse + Joystick")*
- **CPU Speed:** 600 MHz
- **Optimize:** Faster

No external libraries required. `Wire` is built into Teensyduino; the MPU-6050
is talked to with raw register reads (no library dependency).

## Pin map (defaults — edit `config.h` to remap)

| Function       | Pin         | Notes                          |
|----------------|-------------|--------------------------------|
| Buttons (15)   | see config.h | INPUT_PULLUP, active LOW      |
| L stick X / Y  | A10 / A11   | pins 24, 25                    |
| R stick X / Y  | A16 / A17   | pins 40, 41                    |
| Battery ADC    | A12         | pin 26, voltage-divider midpoint |
| LEDs 1–5       | 9–12, 27    | via 220 Ω resistor             |
| I2C (MPU-6050) | 18 / 19     | Default `Wire` (SDA / SCL)     |

## Serial commands

Open the Serial Monitor at **115200 baud**, line ending = Newline.

| Command | Action                                          |
|---------|-------------------------------------------------|
| `CAL`   | Start stick calibration state machine          |
| `SCAN`  | Enter live pin diagnostic mode (`END` to exit) |

Inside calibration, pressing **Enter** advances each step. A bare Enter in
the normal test loop also advances the state machine if calibration is
running, so you can step through it without typing `CAL` more than once.

## Output reference

Combined status line printed at 10 Hz:

```
BTNS: U:0 D:0 L:0 R:0 A:0 B:0 X:0 Y:0 ST:0 SE:0 HM:0 L:0 R:0 V+:0 V-:0 | STICKS: LX:+0 LY:+0 RX:+0 RY:+0 | BATT: raw=1842 voltage=7.21V percent=68%
```

Change events interspersed:

```
PRESSED: A
RELEASED: A
PRESSED: DPAD_UP
```

If an MPU-6050 is present, a separate line at 10 Hz:

```
GYRO: X:+12 Y:-3 Z:+1 | ACCEL: X:+0.02 Y:-0.01 Z:+1.00
```

## Stick calibration walk-through

1. Type `CAL` and press Enter (or pick step 6 from the boot menu).
2. Release both sticks → press **Enter**. Centers are sampled (100 averaged reads).
3. Move **LEFT** stick in full circles to hit every edge → press **Enter**.
4. Move **RIGHT** stick in full circles → press **Enter**.
5. Push LEFT stick **UP** → axis inversion inferred.
6. Push LEFT stick **RIGHT** → axis inversion inferred.
7. Push RIGHT stick **UP** → axis inversion inferred.
8. Push RIGHT stick **RIGHT** → axis inversion inferred.
9. Press **Enter** to dump the `#define` block. Copy into Phase 2's `config.h`.

Convention used: **UP and RIGHT produce positive output**. The `INVERT` flag is
set automatically for any axis whose raw value moves the wrong direction.

## Troubleshooting

| Symptom                                            | Cause / Fix                                                                 |
|----------------------------------------------------|------------------------------------------------------------------------------|
| `WARNING: BTN_X stuck LOW on startup`              | Pin shorted to GND, or button pressed during boot. Check wiring.            |
| Wrong button label on press                        | Re-map the pin in `config.h` for that `BTN_PIN_*` define.                   |
| `voltage=` reads off by ~0.5 V                     | Check divider resistors and `BATT_CAL_SCALE` in `config.h`. Re-verify with the wizard's live battery monitor. |
| LED sweep skips an LED                             | Broken solder joint, wrong polarity, or pin re-mapped. Test with multimeter.|
| `MPU-6050: NOT FOUND`                              | Check 3.3 V / GND / SDA(18) / SCL(19). AD0 should be GND for address 0x68.  |
| Stick live output stuck near 0 in only one direction | Range calibration didn't capture full deflection. Re-run `CAL`.            |
| Calibration prompts skipped immediately            | A stray Enter was buffered. Hit `CAL` again and pause before pressing Enter.|

## Files

- `nintimdo_test.ino` — main sketch (`setup()` + `loop()`)
- `config.h` — pin assignments, tunables, button table
- `buttons.h/cpp` — debounced read + summary + change events
- `sticks.h/cpp` — calibration state machine + live output
- `battery.h/cpp` — ADC → voltage → 2S LiPo percent
- `leds.h/cpp` — 5-LED battery gauge + sweep test
- `mpu6050.h/cpp` — optional raw-I2C gyro/accel probe
