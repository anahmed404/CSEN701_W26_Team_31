#include "limit_switch.h"
#include "debounced_input.h"
#include "hardware/gpio.h"

enum { LIMIT_SWITCH_LOCKOUT_US = 50000u }; // 50 ms bounce lockout

static debounced_input_t limit_switch;
static volatile bool hit_latched = false;
static volatile uint64_t last_hit_us = 0;

static void limit_switch_irq_cb(uint gpio, uint32_t events)
{
    if (gpio == LIMIT_SWITCH_PIN && (events & GPIO_IRQ_EDGE_FALL)) {
        uint64_t now = time_us_64();
        if (now - last_hit_us >= LIMIT_SWITCH_LOCKOUT_US) {
            last_hit_us = now;
            hit_latched = true;
        }
    }
}

void LimitSwitch_Init(void)
{
    debounced_input_init(&limit_switch, LIMIT_SWITCH_PIN);
    hit_latched = false;
    last_hit_us = 0;
    gpio_set_irq_enabled_with_callback(LIMIT_SWITCH_PIN, GPIO_IRQ_EDGE_FALL,
                                       true, &limit_switch_irq_cb);
}

bool LimitSwitch_IsPressed(void)
{
    return debounced_input_read(&limit_switch, LIMIT_SWITCH_PIN);
}

bool LimitSwitch_ConsumeHit(void)
{
    if (hit_latched) {
        hit_latched = false;
        return true;
    }
    return false;
}
