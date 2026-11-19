#include "rgb_led.h"
#include "pico/stdlib.h"

static bool common_anode;

static void init_pin(uint pin)
{
    gpio_init(pin);
    gpio_put(pin, common_anode);
    gpio_set_dir(pin, GPIO_OUT);
}

void RGBLed_Init(bool use_common_anode)
{
    common_anode = use_common_anode;
    init_pin(RGB_LED_RED_PIN);
    init_pin(RGB_LED_GREEN_PIN);
    init_pin(RGB_LED_BLUE_PIN);
}

void RGBLed_Set(bool red, bool green, bool blue)
{
    gpio_put(RGB_LED_RED_PIN, red != common_anode);
    gpio_put(RGB_LED_GREEN_PIN, green != common_anode);
    gpio_put(RGB_LED_BLUE_PIN, blue != common_anode);
}
