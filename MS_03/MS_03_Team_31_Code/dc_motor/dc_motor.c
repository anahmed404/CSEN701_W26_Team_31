#include "dc_motor.h"

#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

static uint32_t motor_speed = 0;
static DCMotor_State motor_state = DC_MOTOR_STATE_STOPPED;
static uint32_t pwm_wrap = DC_MOTOR_PWM_WRAP;
static bool motor_ready = false;

static uint32_t clamp_speed(uint32_t percent)
{
    return percent > 100u ? 100u : percent;
}

static void set_pwm(uint32_t percent)
{
    motor_speed = clamp_speed(percent);
    pwm_set_gpio_level(DC_MOTOR_PIN_EN,
                        (pwm_wrap + 1u) * motor_speed / 100u);
}

bool DCMotor_Init(void)
{
    gpio_init(DC_MOTOR_PIN_IN1);
    gpio_init(DC_MOTOR_PIN_IN2);
    gpio_set_dir(DC_MOTOR_PIN_IN1, GPIO_OUT);
    gpio_set_dir(DC_MOTOR_PIN_IN2, GPIO_OUT);

    gpio_set_function(DC_MOTOR_PIN_EN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(DC_MOTOR_PIN_EN);
    pwm_set_wrap(slice, pwm_wrap);
    pwm_set_clkdiv(slice, DC_MOTOR_PWM_CLKDIV);
    pwm_set_gpio_level(DC_MOTOR_PIN_EN, 0);
    pwm_set_enabled(slice, true);

    DCMotor_Stop();
    motor_ready = true;
    return true;
}

void DCMotor_SetSpeed(uint32_t percent)
{
    if (!motor_ready) {
        return;
    }
    set_pwm(percent);
}

void DCMotor_Forward(uint32_t percent)
{
    if (!motor_ready) {
        return;
    }
    if (motor_state == DC_MOTOR_STATE_BACKWARD) {
        DCMotor_Stop();
        sleep_ms(DC_MOTOR_DIRECTION_CHANGE_DELAY_MS);
    }
    gpio_put(DC_MOTOR_PIN_IN1, 1);
    gpio_put(DC_MOTOR_PIN_IN2, 0);
    motor_state = DC_MOTOR_STATE_FORWARD;
    set_pwm(percent);
}

void DCMotor_Backward(uint32_t percent)
{
    if (!motor_ready) {
        return;
    }
    if (motor_state == DC_MOTOR_STATE_FORWARD) {
        DCMotor_Stop();
        sleep_ms(DC_MOTOR_DIRECTION_CHANGE_DELAY_MS);
    }
    gpio_put(DC_MOTOR_PIN_IN1, 0);
    gpio_put(DC_MOTOR_PIN_IN2, 1);
    motor_state = DC_MOTOR_STATE_BACKWARD;
    set_pwm(percent);
}

void DCMotor_Stop(void)
{
    pwm_set_gpio_level(DC_MOTOR_PIN_EN, 0);
    gpio_put(DC_MOTOR_PIN_IN1, 0);
    gpio_put(DC_MOTOR_PIN_IN2, 0);
    motor_speed = 0;
    motor_state = DC_MOTOR_STATE_STOPPED;
}

void DCMotor_Brake(void)
{
    if (!motor_ready) {
        return;
    }
    gpio_put(DC_MOTOR_PIN_IN1, 1);
    gpio_put(DC_MOTOR_PIN_IN2, 1);
    pwm_set_gpio_level(DC_MOTOR_PIN_EN, pwm_wrap);
    motor_speed = 100;
    motor_state = DC_MOTOR_STATE_BRAKING;
}

uint32_t DCMotor_GetSpeed(void)
{
    return motor_speed;
}

DCMotor_State DCMotor_GetState(void)
{
    return motor_state;
}
