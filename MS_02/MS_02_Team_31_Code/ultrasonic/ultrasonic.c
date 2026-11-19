#include "ultrasonic.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

// ~5 m round-trip ceiling; HC-SR04 echo never lasts this long in-range.
enum { ULTRASONIC_TIMEOUT_US = 30000u };
enum { ULTRASONIC_TRIG_PULSE_US = 10u };

void Ultrasonic_Init(void)
{
    gpio_init(ULTRASONIC_PIN_TRIG);
    gpio_set_dir(ULTRASONIC_PIN_TRIG, GPIO_OUT);
    gpio_put(ULTRASONIC_PIN_TRIG, 0);

    gpio_init(ULTRASONIC_PIN_ECHO);
    gpio_set_dir(ULTRASONIC_PIN_ECHO, GPIO_IN);
}

bool Ultrasonic_ReadCm(float *distance_cm)
{
    if (!distance_cm) {
        return false;
    }

    gpio_put(ULTRASONIC_PIN_TRIG, 0);
    busy_wait_us(2);
    gpio_put(ULTRASONIC_PIN_TRIG, 1);
    busy_wait_us(ULTRASONIC_TRIG_PULSE_US);
    gpio_put(ULTRASONIC_PIN_TRIG, 0);

    absolute_time_t deadline = make_timeout_time_us(ULTRASONIC_TIMEOUT_US);

    while (!gpio_get(ULTRASONIC_PIN_ECHO)) {
        if (time_reached(deadline)) {
            return false;
        }
    }

    uint64_t echo_start = time_us_64();

    while (gpio_get(ULTRASONIC_PIN_ECHO)) {
        if (time_reached(deadline)) {
            return false;
        }
    }

    uint64_t pulse_us = time_us_64() - echo_start;
    if (pulse_us == 0u) {
        return false;
    }

    // Speed of sound ~343 m/s => cm = us / 58
    *distance_cm = (float)pulse_us / 58.0f;
    return true;
}

bool Ultrasonic_IsWithinTolerance(float target_cm, float tolerance_cm)
{
    float reading = 0.0f;
    if (!Ultrasonic_ReadCm(&reading)) {
        return false;
    }
    float error = reading - target_cm;
    if (error < 0.0f) {
        error = -error;
    }
    return error <= tolerance_cm;
}
