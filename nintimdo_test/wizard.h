#ifndef NINTIMDO_WIZARD_H
#define NINTIMDO_WIZARD_H

#include "config.h"

// Interactive guided setup. Walks through every subsystem and prints a final
// config.h block ready for paste.
//
// Trigger from main:
//   - call wizard_init() in setup()
//   - call wizard_update() every loop iteration
//   - call wizard_consume_serial(c) for every byte you read from Serial
//   - call wizard_is_active() to gate normal status printing

void wizard_init();
void wizard_update();
void wizard_consume_serial(char c);
bool wizard_is_active();

// Live pin-scan diagnostic mode. Can be entered at any time (during wizard or
// normal test loop). Prints which pins are LOW continuously.
void wizard_enter_scan_mode();
void wizard_exit_scan_mode();
bool wizard_in_scan_mode();

#endif // NINTIMDO_WIZARD_H
