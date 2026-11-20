#ifndef LIMIT_SWITCH_H
#define LIMIT_SWITCH_H

#include <stdbool.h>

enum { LIMIT_SWITCH_PIN = 8 };

void LimitSwitch_Init(void);
// Poll regularly. The result is the debounced pressed state.
bool LimitSwitch_IsPressed(void);

#endif
