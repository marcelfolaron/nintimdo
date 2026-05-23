# Nintimdo Controller (Phase 2)

USB HID gamepad firmware for the Teensy 4.1 handheld. Plug into a Raspberry Pi
running RetroPie (or any Linux/Windows/macOS host) and it shows up as a
standard joystick — no driver needed.

## Build settings

In the Arduino IDE with Teensyduino installed:

- **Board:** Teensy 4.1
- **USB Type:** `Serial + Keyboard + Mouse + Joystick`  *(required — the Joystick library only exists in this mode)*
- **CPU Speed:** 600 MHz
- **Optimize:** Faster

Open `nintimdo_controller.ino` and upload.

## HID layout

| Physical button | HID button (joystick) | Common RetroArch name |
|-----------------|-----------------------|-----------------------|
| A               | 1                     | A                     |
| B               | 2                     | B                     |
| X               | 3                     | X                     |
| Y               | 4                     | Y                     |
| L (shoulder)    | 5                     | L1                    |
| R (shoulder)    | 6                     | R1                    |
| Select          | 7                     | Select                |
| Start           | 8                     | Start                 |
| Home            | 9                     | Guide / Hotkey        |

D-pad shows up as a **HAT switch** (the standard 8-direction control). Both
sticks are present as analog axes:

| Axis        | HID axis  |
|-------------|-----------|
| L stick X   | X         |
| L stick Y   | Y         |
| R stick X   | Z         |
| R stick Y   | Z-rotate  |

**Vol +/-** are sent as HID keyboard media keys
(`KEY_MEDIA_VOLUME_INC` / `KEY_MEDIA_VOLUME_DEC`), so they adjust the host's
system volume directly — no emulator binding needed. Holding them auto-repeats
after ~400ms.

## Configuration

`config.h` carries:

1. **Pin assignments** — discovered by the Phase 1 wizard.
2. **Stick calibration constants** — `L_X_CENTER`, `L_X_MIN`, `L_X_MAX`, ... etc.
   — pasted in from the wizard's export step.
3. **`BATT_CAL_SCALE`** — empirical battery-divider trim from the wizard.

Re-run the Phase 1 sketch (`../nintimdo_test/`) any time the hardware changes
and paste the new values back in here.

## RetroPie setup

1. Plug the Teensy in via USB.
2. From EmulationStation's main menu, choose **Configure Input**.
3. Walk through the prompts — it will detect the gamepad automatically and
   ask you to press each button.
4. Done. Volume buttons work everywhere immediately (they're keyboard media
   keys, not gamepad buttons).

## Files

- `nintimdo_controller.ino` — main HID loop
- `config.h`                — pins, calibration constants, button table
- `buttons.h/cpp`           — debounced reads, edge detection
- `sticks.h/cpp`            — calibrated stick reads → 0..1023 with deadzone
- `battery.h/cpp`           — pack voltage + percent estimate
- `leds.h/cpp`              — 5-LED battery gauge with low-battery blink
