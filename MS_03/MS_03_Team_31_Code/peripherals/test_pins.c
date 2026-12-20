#include <stdio.h>
#include "pico/stdlib.h"

static const uint USED_PINS[] = {
    27
};

int main(void)
{
    stdio_init_all();

    for (size_t i = 0; i < sizeof(USED_PINS) / sizeof(USED_PINS[0]); i++) {
        uint pin = USED_PINS[i];
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        gpio_put(pin, 1);
    }

    sleep_ms(2000);
    printf("GPIO pin set HIGH (3.3 V):\n");
    printf("GP27 (ADC1, Pin 32)\n");

    while (true) {
        tight_loop_contents();
    }
}
