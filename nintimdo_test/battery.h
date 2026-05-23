#ifndef NINTIMDO_BATTERY_H
#define NINTIMDO_BATTERY_H

#include "config.h"

void     battery_init();
uint16_t battery_read_raw();         // averaged
float    battery_read_voltage();     // volts on the pack (post-divider corrected)
uint8_t  battery_voltage_to_percent(float v);
void     battery_print_status();     // BATT: raw=.. voltage=..V percent=..%

#endif // NINTIMDO_BATTERY_H
