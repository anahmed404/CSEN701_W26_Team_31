#include <stdio.h>

#include "pico/stdlib.h"
#include "limit_switch.h"
#include "passive_buzzer.h"
#include "potentiometer.h"
#include "push_button.h"
#include "rgb_led.h"

static const struct {
    const char *name;
    bool red;
    bool green;
    bool blue;
} colors[] = {
    {"off", false, false, false},
    {"red", true, false, false},
    {"green", false, true, false},
    {"blue", false, false, true},
    {"white", true, true, true}
};

static bool report_change(const char *name, bool pressed, bool *previous)
{
    if (pressed == *previous) {
        return false;
    }

    *previous = pressed;
    printf("%s %s\n", name, pressed ? "pressed" : "released");
    return pressed;
}

int main(void)
{
    stdio_init_all();
    PushButton_Init();
    LimitSwitch_Init();
    RGBLed_Init(COMPONENT_TEST_COMMON_ANODE);
    PassiveBuzzer_Init();
    Potentiometer_Init();

    bool color_pressed = false;
    bool tone_pressed = false;
    bool limit_pressed = false;
    uint color_index = 0;
    bool tone_playing = false;
    absolute_time_t tone_ends_at = get_absolute_time();
    absolute_time_t next_report = get_absolute_time();

    while (true) {
        if (report_change("Color button", PushButton_IsPressed(PUSH_BUTTON_1_PIN), &color_pressed)) {
            color_index = (color_index + 1) % (sizeof colors / sizeof colors[0]);
            RGBLed_Set(colors[color_index].red, colors[color_index].green, colors[color_index].blue);
            printf("RGB %s\n", colors[color_index].name);
        }
        if (report_change("Tone button", PushButton_IsPressed(PUSH_BUTTON_2_PIN), &tone_pressed)) {
            PassiveBuzzer_Start();
            tone_ends_at = make_timeout_time_ms(200);
            tone_playing = true;
            printf("Buzzer %u Hz\n", (unsigned)PASSIVE_BUZZER_TONE_HZ);
        }
        report_change("Limit switch", LimitSwitch_IsPressed(), &limit_pressed);

        if (tone_playing && time_reached(tone_ends_at)) {
            PassiveBuzzer_Stop();
            tone_playing = false;
        }

        if (time_reached(next_report)) {
            uint16_t reading = Potentiometer_ReadRaw();
            printf("Pot %4u / %u (%3u%%) | color button %u | tone button %u | limit %u | RGB %s\n",
                   (unsigned)reading, (unsigned)POTENTIOMETER_ADC_MAX,
                   Potentiometer_ToPercent(reading), (unsigned)color_pressed,
                   (unsigned)tone_pressed, (unsigned)limit_pressed, colors[color_index].name);
            next_report = make_timeout_time_ms(250);
        }
        sleep_ms(1);
    }
}
