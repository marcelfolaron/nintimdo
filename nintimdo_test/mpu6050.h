#ifndef NINTIMDO_MPU6050_H
#define NINTIMDO_MPU6050_H

#include "config.h"

bool mpu_init();         // Probes WHO_AM_I; wakes device. Returns true if present.
bool mpu_is_present();
void mpu_read();         // Bursts 14 bytes from 0x3B into module-local storage.
void mpu_print();        // GYRO: X:.. Y:.. Z:.. | ACCEL: X:.. Y:.. Z:..

#endif // NINTIMDO_MPU6050_H
