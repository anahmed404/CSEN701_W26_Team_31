#ifndef RGB_LED_H
#define RGB_LED_H

#include <stdbool.h>

enum {
    RGB_LED_RED_PIN = 10,
    RGB_LED_GREEN_PIN = 11,
    RGB_LED_BLUE_PIN = 12
};

void RGBLed_Init(bool common_anode);
void RGBLed_Set(bool red, bool green, bool blue);

#endif
