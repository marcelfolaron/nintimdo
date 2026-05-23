# Nintimdo RP v2

A handheld controller built around a Teensy 4.1, designed to function as a USB
HID gamepad for Raspberry Pi / RetroPie and other systems.

## Sketches

- **`nintimdo_test/`** — Phase 1: standalone test & calibration firmware.
  Boot wizard walks through LED, button discovery, battery monitor, stick
  mapping, and range calibration. Outputs a config block to paste back into
  `config.h`. Use this once to characterize the hardware.
- **`nintimdo_controller/`** — Phase 2: the actual HID gamepad firmware.
  Reads calibrated buttons + sticks and presents them to the host as a
  standard USB joystick. Volume buttons send keyboard media keys.

## Hardware

- Teensy 4.1 (600 MHz, USB Type "Serial + Keyboard + Mouse + Joystick" for Phase 2)
- 2× analog thumbsticks (4 ADC pins)
- 15 buttons (DPad ×4, ABXY, L/R shoulders, Start/Select/Home, Vol±)
- 5-LED battery gauge (red, yellow ×2, blue ×2)
- 2S LiPo pack with TP5100 charge management
- Battery voltage divider (10kΩ / 4.7kΩ → ADC)
- Optional MPU-6050 IMU on I2C

See each sketch's README for build settings and pin map details.

## Build

Open the chosen sketch in the Arduino IDE with Teensyduino installed. Select
**Teensy 4.1** as the board. For Phase 2, set **USB Type = "Serial + Keyboard
+ Mouse + Joystick"**. Upload.
