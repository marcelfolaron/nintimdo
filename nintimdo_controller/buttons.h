#ifndef NINTIMDO_CONTROLLER_BUTTONS_H
#define NINTIMDO_CONTROLLER_BUTTONS_H

#include "config.h"

void buttons_init();
void buttons_update();              // call every loop
bool buttons_pressed(uint8_t id);   // true while held
bool buttons_just_pressed(uint8_t id);   // edge: consumed by reader
bool buttons_just_released(uint8_t id);  // edge: consumed by reader

#endif
