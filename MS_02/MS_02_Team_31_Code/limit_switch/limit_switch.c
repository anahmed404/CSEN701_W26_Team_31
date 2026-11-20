#include "limit_switch.h"
#include "debounced_input.h"

static debounced_input_t limit_switch;

void LimitSwitch_Init(void)
{
    debounced_input_init(&limit_switch, LIMIT_SWITCH_PIN);
}

bool LimitSwitch_IsPressed(void)
{
    return debounced_input_read(&limit_switch, LIMIT_SWITCH_PIN);
}
