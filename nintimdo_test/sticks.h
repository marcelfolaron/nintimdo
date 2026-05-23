#ifndef NINTIMDO_STICKS_H
#define NINTIMDO_STICKS_H

#include "config.h"

struct StickCal {
  int16_t l_x_center, l_y_center, r_x_center, r_y_center;
  int16_t l_x_min, l_x_max, l_y_min, l_y_max;
  int16_t r_x_min, r_x_max, r_y_min, r_y_max;
  bool    l_x_invert, l_y_invert, r_x_invert, r_y_invert;
};

// Axis IDs for runtime pin remapping (used by the wizard's stick discovery).
enum StickAxis {
  SAX_L_X = 0,
  SAX_L_Y,
  SAX_R_X,
  SAX_R_Y,
};

void sticks_init();
void sticks_update();              // call every loop - drives calibration state machine
bool sticks_in_calibration();
void sticks_start_calibration();   // triggered by "CAL" command or menu selection
void sticks_signal_continue();     // call when serial Enter arrives while in calibration
void sticks_set_pin(uint8_t axis, uint8_t pin);  // wizard applies discovered wiring
uint8_t sticks_get_pin(uint8_t axis);            // read back current assignment
void sticks_print_live();          // STICKS: LX:+0 LY:+0 RX:+0 RY:+0  (-100..+100)
void sticks_print_defines();       // dump the #define block for paste into Phase 2

#endif // NINTIMDO_STICKS_H
