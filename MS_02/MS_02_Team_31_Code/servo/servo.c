/**
 * servo.c - Hobby servo driver (SG90 / MG90) for the Raspberry Pi Pico W
 * See servo.h for usage notes.
 */
#include "servo.h"

#include "hardware/clocks.h"
#include "hardware/pwm.h"

/* Absolute safety limits for raw pulses (us). */
#define SERVO_ABS_MIN_US 400u
#define SERVO_ABS_MAX_US 2600u

static float clamp_angle(float angle) {
    if (angle < SERVO_MIN_ANGLE) return SERVO_MIN_ANGLE;
    if (angle > SERVO_MAX_ANGLE) return SERVO_MAX_ANGLE;
    return angle;
}

static uint16_t angle_to_us(const Servo *s, float angle) {
    float span = (float)(s->max_us - s->min_us);
    return (uint16_t)(s->min_us + (angle / SERVO_MAX_ANGLE) * span + 0.5f);
}

/* Write a pulse width to the PWM compare register.
 * The slice counter ticks once per microsecond, so level == pulse in us. */
static void write_level(const Servo *s, uint16_t pulse_us) {
    pwm_set_chan_level(s->slice, s->channel, pulse_us);
}

void servo_init(Servo *s, uint pin, float start_angle) {
    s->pin     = pin;
    s->slice   = pwm_gpio_to_slice_num(pin);
    s->channel = pwm_gpio_to_channel(pin);
    s->min_us  = SERVO_DEFAULT_MIN_US;
    s->max_us  = SERVO_DEFAULT_MAX_US;
    s->enabled = true;

    gpio_set_function(pin, GPIO_FUNC_PWM);

    /* Divide the system clock (125 MHz on Pico W) down to 1 MHz:
     * 1 counter tick = 1 us. Then wrap at 20000 ticks -> 20 ms -> 50 Hz.
     *
     * We deliberately use pwm_set_clkdiv/pwm_set_wrap instead of pwm_init():
     * pwm_init() clears BOTH channels' levels, which would kill the other
     * servo if two servos share this slice. These calls leave levels alone. */
    float div = (float)clock_get_hz(clk_sys) / 1000000.0f;
    pwm_set_clkdiv(s->slice, div);
    pwm_set_wrap(s->slice, SERVO_PERIOD_US - 1);

    s->angle = clamp_angle(start_angle);
    write_level(s, angle_to_us(s, s->angle));   /* set level BEFORE enabling */
    pwm_set_enabled(s->slice, true);
}

void servo_set_pulse_range(Servo *s, uint16_t min_us, uint16_t max_us) {
    if (min_us < SERVO_ABS_MIN_US) min_us = SERVO_ABS_MIN_US;
    if (max_us > SERVO_ABS_MAX_US) max_us = SERVO_ABS_MAX_US;
    if (min_us >= max_us) return;               /* ignore invalid range */
    s->min_us = min_us;
    s->max_us = max_us;
    if (s->enabled) write_level(s, angle_to_us(s, s->angle));
}

void servo_set_angle(Servo *s, float angle) {
    s->angle = clamp_angle(angle);
    s->enabled = true;
    write_level(s, angle_to_us(s, s->angle));
}

float servo_get_angle(const Servo *s) {
    return s->angle;
}

void servo_move_smooth(Servo *s, float target_angle, uint32_t ms_per_degree) {
    target_angle = clamp_angle(target_angle);
    float a = s->angle;
    while (a != target_angle) {
        if (a < target_angle) {
            a += 1.0f;
            if (a > target_angle) a = target_angle;
        } else {
            a -= 1.0f;
            if (a < target_angle) a = target_angle;
        }
        servo_set_angle(s, a);
        sleep_ms(ms_per_degree);
    }
}

void servo_write_us(Servo *s, uint16_t pulse_us) {
    if (pulse_us < SERVO_ABS_MIN_US) pulse_us = SERVO_ABS_MIN_US;
    if (pulse_us > SERVO_ABS_MAX_US) pulse_us = SERVO_ABS_MAX_US;
    s->enabled = true;
    write_level(s, pulse_us);
}

void servo_disable(Servo *s) {
    s->enabled = false;
    write_level(s, 0);          /* level 0 = no pulse; slice stays running */
}

void servo_enable(Servo *s) {
    servo_set_angle(s, s->angle);
}
