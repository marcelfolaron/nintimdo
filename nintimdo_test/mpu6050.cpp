#include "mpu6050.h"
#include <Wire.h>

// MPU-6050 registers
static const uint8_t REG_PWR_MGMT_1   = 0x6B;
static const uint8_t REG_WHO_AM_I     = 0x75;
static const uint8_t REG_ACCEL_XOUT_H = 0x3B;

// Sensitivity for default ranges (±2g, ±250°/s)
static const float ACCEL_LSB_PER_G   = 16384.0f;
static const float GYRO_LSB_PER_DPS  = 131.0f;

static bool    present = false;
static int16_t ax_raw, ay_raw, az_raw;
static int16_t gx_raw, gy_raw, gz_raw;

static bool write_reg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_I2C_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool read_reg(uint8_t reg, uint8_t* out) {
  Wire.beginTransmission(MPU_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_I2C_ADDR, 1) != 1) return false;
  *out = Wire.read();
  return true;
}

bool mpu_init() {
  Wire.begin();
  Wire.setClock(400000);

  uint8_t who = 0;
  if (!read_reg(REG_WHO_AM_I, &who) || (who != 0x68 && who != 0x70 && who != 0x71 && who != 0x72)) {
    // Some clones report 0x70-0x72. If still nothing useful, mark absent.
    present = false;
    Serial.println(F("MPU-6050: NOT FOUND - skipping"));
    return false;
  }
  // Wake the device (default config registers leave +-2g / +-250dps).
  if (!write_reg(REG_PWR_MGMT_1, 0x00)) {
    present = false;
    Serial.println(F("MPU-6050: FOUND but failed to wake"));
    return false;
  }
  present = true;
  Serial.print(F("MPU-6050: DETECTED at 0x")); Serial.println(MPU_I2C_ADDR, HEX);
  return true;
}

bool mpu_is_present() { return present; }

void mpu_read() {
  if (!present) return;
  Wire.beginTransmission(MPU_I2C_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  if (Wire.endTransmission(false) != 0) return;
  if (Wire.requestFrom((int)MPU_I2C_ADDR, 14) != 14) return;

  ax_raw = (Wire.read() << 8) | Wire.read();
  ay_raw = (Wire.read() << 8) | Wire.read();
  az_raw = (Wire.read() << 8) | Wire.read();
  (void)((Wire.read() << 8) | Wire.read());  // temp - discarded
  gx_raw = (Wire.read() << 8) | Wire.read();
  gy_raw = (Wire.read() << 8) | Wire.read();
  gz_raw = (Wire.read() << 8) | Wire.read();
}

static void print_signed_int(int v) {
  if (v >= 0) Serial.print('+');
  Serial.print(v);
}

static void print_signed_float(float v) {
  if (v >= 0) Serial.print('+');
  Serial.print(v, 2);
}

void mpu_print() {
  if (!present) return;
  int gx = (int)(gx_raw / GYRO_LSB_PER_DPS);
  int gy = (int)(gy_raw / GYRO_LSB_PER_DPS);
  int gz = (int)(gz_raw / GYRO_LSB_PER_DPS);
  float ax = ax_raw / ACCEL_LSB_PER_G;
  float ay = ay_raw / ACCEL_LSB_PER_G;
  float az = az_raw / ACCEL_LSB_PER_G;
  Serial.print(F("GYRO: X:"));  print_signed_int(gx);
  Serial.print(F(" Y:"));       print_signed_int(gy);
  Serial.print(F(" Z:"));       print_signed_int(gz);
  Serial.print(F(" | ACCEL: X:")); print_signed_float(ax);
  Serial.print(F(" Y:"));          print_signed_float(ay);
  Serial.print(F(" Z:"));          print_signed_float(az);
  Serial.println();
}
