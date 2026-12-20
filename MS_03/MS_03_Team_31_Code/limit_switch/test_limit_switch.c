#include <stdio.h>

#include "pico/stdlib.h"
#include "limit_switch.h"

int main(void)
{
    stdio_init_all();
    LimitSwitch_Init();
    sleep_ms(2000);
    (void)LimitSwitch_ConsumeHit();
    printf("Tap vibration sensor or press limit switch on GP%u.\n", (unsigned)LIMIT_SWITCH_PIN);

    bool previous = false;
    unsigned int hits = 0;
    while (true) {
        if (LimitSwitch_ConsumeHit()) {
            hits++;
            printf("Hit detected (IRQ)! #%u\n", hits);
        }
        bool pressed = LimitSwitch_IsPressed();
        if (pressed != previous) {
            printf("Limit switch %s\n", pressed ? "pressed" : "released");
            previous = pressed;
        }
        sleep_ms(1);
    }
}
