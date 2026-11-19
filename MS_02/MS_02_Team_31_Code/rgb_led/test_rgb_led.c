#include <stdio.h>

#include "pico/stdlib.h"
#include "rgb_led.h"

int main(void)
{
    const struct {
        const char *name;
        bool red;
        bool green;
        bool blue;
    } steps[] = {
        {"red", true, false, false},
        {"green", false, true, false},
        {"blue", false, false, true},
        {"white", true, true, true},
        {"off", false, false, false}
    };

    stdio_init_all();
    RGBLed_Init(COMPONENT_TEST_COMMON_ANODE);
    while (true) {
        for (uint i = 0; i < sizeof steps / sizeof steps[0]; ++i) {
            RGBLed_Set(steps[i].red, steps[i].green, steps[i].blue);
            printf("RGB LED %s\n", steps[i].name);
            sleep_ms(1000);
        }
    }
}
