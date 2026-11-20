#ifndef DEBOUNCED_INPUT_H
#define DEBOUNCED_INPUT_H

#include "pico/stdlib.h"

typedef struct {
    bool raw_pressed;
    bool pressed;
    absolute_time_t changed_at;
} debounced_input_t;

static inline void debounced_input_init(debounced_input_t *input, uint pin)
{
    gpio_init(pin);
    gpio_pull_up(pin);
    *input = (debounced_input_t){
        .changed_at = get_absolute_time()
    };
}

// Call regularly to obtain the stable state of an active-low switch.
static inline bool debounced_input_read(debounced_input_t *input, uint pin)
{
    const uint debounce_ms = 20;
    const bool raw_pressed = !gpio_get(pin);
    const absolute_time_t now = get_absolute_time();

    if (raw_pressed != input->raw_pressed) {
        input->raw_pressed = raw_pressed;
        input->changed_at = now;
    }

    if (absolute_time_diff_us(input->changed_at, now) >= debounce_ms * 1000u) {
        input->pressed = raw_pressed;
    }
    return input->pressed;
}

#endif
