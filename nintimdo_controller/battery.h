#ifndef NINTIMDO_CONTROLLER_BATTERY_H
#define NINTIMDO_CONTROLLER_BATTERY_H

#include "config.h"

void    battery_init();
float   battery_read_voltage();
uint8_t battery_voltage_to_percent(float v);

#endif
