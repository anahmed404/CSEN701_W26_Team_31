#include <stdio.h>

#include "pico/stdlib.h"
#include "push_button.h"

int main(void)
{
    const uint pins[] = {PUSH_BUTTON_1_PIN, PUSH_BUTTON_2_PIN};
    bool previous[] = {false, false};
    stdio_init_all();
    PushButton_Init();
    sleep_ms(2000);
    printf("Press and release the buttons on GP%u and GP%u.\n", pins[0], pins[1]);

    while (true) {
        for (uint i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
            bool pressed = PushButton_IsPressed(pins[i]);
            if (pressed != previous[i]) {
                printf("Button on GP%u %s\n", pins[i], pressed ? "pressed" : "released");
                previous[i] = pressed;
            }
        }
        sleep_ms(1);
    }
}
