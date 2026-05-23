#ifndef NINTIMDO_BUTTONS_H
#define NINTIMDO_BUTTONS_H

#include "config.h"

void buttons_init();
void buttons_update();
void buttons_print_summary();           // BTNS: U:0 D:0 ...
void buttons_emit_change_events();      // PRESSED: A / RELEASED: A
bool buttons_pressed(uint8_t id);       // debounced state (true = pressed)
bool buttons_just_pressed(uint8_t id);  // edge: true once per press, consumed on read
void buttons_set_pin(uint8_t id, uint8_t pin);  // wizard: remap a button to a new pin
void buttons_refresh();                          // re-sample stable state from current pins

#endif // NINTIMDO_BUTTONS_H
