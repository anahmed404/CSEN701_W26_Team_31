#include "passive_buzzer.h"

#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

static uint16_t tone_level;

void PassiveBuzzer_Init(void)
{
    const uint divider = 4;
    const uint counts = clock_get_hz(clk_sys) / (divider * PASSIVE_BUZZER_TONE_HZ);
    tone_level = counts / 2;

    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv_int(&config, divider);
    pwm_config_set_wrap(&config, counts - 1);
    pwm_init(pwm_gpio_to_slice_num(PASSIVE_BUZZER_PIN), &config, true);
    gpio_set_function(PASSIVE_BUZZER_PIN, GPIO_FUNC_PWM);
}

void PassiveBuzzer_Start(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, tone_level);
}

void PassiveBuzzer_Stop(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, 0);
}
