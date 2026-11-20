#include "push_button.h"
#include "debounced_input.h"

static debounced_input_t button_1;
static debounced_input_t button_2;

void PushButton_Init(void)
{
    debounced_input_init(&button_1, PUSH_BUTTON_1_PIN);
    debounced_input_init(&button_2, PUSH_BUTTON_2_PIN);
}

bool PushButton_IsPressed(unsigned int pin)
{
    switch (pin) {
    case PUSH_BUTTON_1_PIN:
        return debounced_input_read(&button_1, pin);
    case PUSH_BUTTON_2_PIN:
        return debounced_input_read(&button_2, pin);
    default:
        return false;
    }
}
