#ifndef PUMP_H
#define PUMP_H

#include <stdbool.h>

// PB0 -> A-IA, PB1 -> A-IB (compatible dual-input H-bridge).
// Call once before using pump_set_running; initialization stops the motor.
void pump_init(void);
void pump_set_running(bool running);

#endif
