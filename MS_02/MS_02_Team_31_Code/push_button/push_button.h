#ifndef PUSH_BUTTON_H
#define PUSH_BUTTON_H

#include <stdbool.h>

enum {
    PUSH_BUTTON_1_PIN = 6,
    PUSH_BUTTON_2_PIN = 2
};

void PushButton_Init(void);
// Poll regularly. The result is the debounced pressed state.
bool PushButton_IsPressed(unsigned int pin);

#endif
