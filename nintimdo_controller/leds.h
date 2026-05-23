#ifndef NINTIMDO_CONTROLLER_LEDS_H
#define NINTIMDO_CONTROLLER_LEDS_H

#include "config.h"

void leds_init();
void leds_update(uint8_t percent);  // 5-LED battery gauge; blinks LED1 under 20%

#endif
