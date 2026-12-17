#include <stdio.h>

#include "hardware/pwm.h"
#include "pico/stdlib.h"
#include "reward.h"

// Matches reward/reward.c exactly: 50 Hz PWM at 1 MHz tick.
enum {
    REWARD_SERVO_WRAP = 19999u,
    RAMP_STEP_MS = 15u,
    HOLD_MS = 3000u
};

static void reward_servo_write_us(uint16_t pulse_us)
{
    pwm_set_gpio_level(REWARD_SERVO_PIN, pulse_us);
}

static void reward_servo_ramp(uint16_t from_us, uint16_t to_us, uint32_t duration_ms)
{
    const uint32_t steps = duration_ms / RAMP_STEP_MS;
    for (uint32_t i = 1; i <= steps; ++i) {
        float t = (float)i / (float)steps;
        float eased = t * t * (3.0f - 2.0f * t); // smoothstep ease-in / ease-out
        float pos = (float)from_us + eased * ((float)to_us - (float)from_us);
        reward_servo_write_us((uint16_t)(pos + 0.5f));
        sleep_ms(RAMP_STEP_MS);
    }
    reward_servo_write_us(to_us);
}

int main(void)
{
    stdio_init_all();

    gpio_set_function(REWARD_SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(REWARD_SERVO_PIN);
    pwm_set_clkdiv(slice, 125.0f); // 125 MHz / 125 = 1 MHz (1 us per tick)
    pwm_set_wrap(slice, REWARD_SERVO_WRAP);
    reward_servo_write_us(REWARD_SERVO_CLOSED_US);
    pwm_set_enabled(slice, true);

    sleep_ms(2000);
    printf("Reward servo graceful open/close test started on GP%u (Pin 17)\n",
           (unsigned)REWARD_SERVO_PIN);

    while (true) {
        printf("Reward servo: CLOSED (80 deg / %u us)\n",
               (unsigned)REWARD_SERVO_CLOSED_US);
        sleep_ms(HOLD_MS);

        printf("Reward servo: OPENING gracefully -> 15 deg (%u us over %u ms)\n",
               (unsigned)REWARD_SERVO_OPEN_US, (unsigned)REWARD_SERVO_MOVE_MS);
        reward_servo_ramp(REWARD_SERVO_CLOSED_US, REWARD_SERVO_OPEN_US, REWARD_SERVO_MOVE_MS);
        sleep_ms(HOLD_MS);

        printf("Reward servo: CLOSING gracefully -> 80 deg (%u us over %u ms)\n",
               (unsigned)REWARD_SERVO_CLOSED_US, (unsigned)REWARD_SERVO_MOVE_MS);
        reward_servo_ramp(REWARD_SERVO_OPEN_US, REWARD_SERVO_CLOSED_US, REWARD_SERVO_MOVE_MS);
    }
}
