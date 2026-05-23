#ifndef NINTIMDO_CONTROLLER_STICKS_H
#define NINTIMDO_CONTROLLER_STICKS_H

#include "config.h"

void sticks_init();

// Read and return calibrated axes in the Teensy Joystick library's 0..1023 range
// (center = 512). Deadzone and inversion are applied per axis.
void sticks_read(uint16_t* lx, uint16_t* ly, uint16_t* rx, uint16_t* ry);

#endif
