#include <stdio.h>
#include "pico/stdlib.h"

static const uint USED_PINS[] = {
    18, 20, 22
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
    printf("H-bridge GPIO pins set HIGH (3.3 V):\n");
    printf("GP18 (ENA, Pin 24), GP20 (IN2, Pin 26), GP22 (IN1, Pin 29)\n");

    while (true) {
        tight_loop_contents();
    }
}
