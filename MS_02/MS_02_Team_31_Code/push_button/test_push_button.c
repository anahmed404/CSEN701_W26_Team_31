#include <stdio.h>

#include "pico/stdlib.h"
#include "push_button.h"

int main(void)
{
    const uint pins[] = {PUSH_BUTTON_1_PIN, PUSH_BUTTON_2_PIN};
    const char *labels[] = {"Button 1 (Start)", "Button 2 (Reset)"};
    bool previous[] = {false, false};
    stdio_init_all();
    PushButton_Init();
    sleep_ms(2000);
    printf("Press and release %s on GP%u and %s on GP%u.\n",
           labels[0], pins[0], labels[1], pins[1]);

    while (true) {
        for (uint i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
            bool pressed = PushButton_IsPressed(pins[i]);
            if (pressed != previous[i]) {
                printf("%s (GP%u) %s\n", labels[i], pins[i], pressed ? "pressed" : "released");
                previous[i] = pressed;
            }
        }
        sleep_ms(1);
    }
}
