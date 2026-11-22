#include <stdio.h>
#include "pico/stdlib.h"

static const uint USED_PINS[] = {
    0, 1, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 16, 17, 18, 19, 20, 26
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
    printf("All used GPIO pins set HIGH (3.3 V):\n");
    printf("GP0, GP1, GP4, GP5, GP6, GP7, GP8, GP10, GP11, GP12, GP13, GP14, GP16, GP17, GP18, GP19, GP20, GP26\n");

    while (true) {
        tight_loop_contents();
    }
}
