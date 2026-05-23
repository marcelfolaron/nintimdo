#ifndef NINTIMDO_LEDS_H
#define NINTIMDO_LEDS_H

#include "config.h"

void leds_init();
void leds_sweep_test();              // boot-time animation
void leds_update(uint8_t percent);   // call ~1Hz; lights 0-5 LEDs by battery %, blinks LED1 under 20%

#endif // NINTIMDO_LEDS_H
