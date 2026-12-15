#include "passive_buzzer.h"

#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

enum {
    BUZZER_PWM_DIVIDER = 16
};

static uint16_t tone_level;

void PassiveBuzzer_Init(void)
{
    const uint counts = clock_get_hz(clk_sys) / (BUZZER_PWM_DIVIDER * PASSIVE_BUZZER_TONE_HZ);
    tone_level = (uint16_t)(counts / 2u);

    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv_int(&config, BUZZER_PWM_DIVIDER);
    pwm_config_set_wrap(&config, (uint16_t)(counts - 1u));
    pwm_init(pwm_gpio_to_slice_num(PASSIVE_BUZZER_PIN), &config, true);
    gpio_set_function(PASSIVE_BUZZER_PIN, GPIO_FUNC_PWM);
    gpio_set_drive_strength(PASSIVE_BUZZER_PIN, GPIO_DRIVE_STRENGTH_12MA);
}

void PassiveBuzzer_SetFrequency(uint32_t freq_hz)
{
    if (freq_hz == 0u) {
        PassiveBuzzer_Stop();
        return;
    }

    uint32_t counts = clock_get_hz(clk_sys) / (BUZZER_PWM_DIVIDER * freq_hz);
    if (counts < 2u) {
        counts = 2u;
    } else if (counts > 65536u) {
        counts = 65536u;
    }

    tone_level = (uint16_t)(counts / 2u);
    pwm_set_wrap(pwm_gpio_to_slice_num(PASSIVE_BUZZER_PIN), (uint16_t)(counts - 1u));
}

void PassiveBuzzer_Start(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, tone_level);
}

void PassiveBuzzer_Stop(void)
{
    pwm_set_gpio_level(PASSIVE_BUZZER_PIN, 0);
}
