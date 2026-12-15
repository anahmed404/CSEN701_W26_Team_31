#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "launcher.h"
#include "pico/stdlib.h"
#include "potentiometer.h"
#include "push_button.h"
#include "servo.h"

#define POT_INVERT 1
#define POT_AVG_SAMPLES 8

enum {
    AIM_SERVO_PIN = 0,       // GP0 (Pin 1), PWM Slice 0A
    GATE_SERVO_PIN = 1,      // GP1 (Pin 2), PWM Slice 0B
    ANGLE_POLL_MS = 100,
    ANGLE_KEEPALIVE_MS = 500,
    GATE_SETTLE_MS = 250     // Ignore pot ADC noise while gate servo finishes moving
};

static uint16_t read_pot_averaged(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < POT_AVG_SAMPLES; i++) {
        sum += Potentiometer_ReadRaw();
    }
    return (uint16_t)(sum / POT_AVG_SAMPLES);
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    Potentiometer_Init();
    PushButton_Init();

    Servo aim_servo;
    Servo gate_servo;
    servo_init(&aim_servo, AIM_SERVO_PIN, 90.0f);
    servo_init(&gate_servo, GATE_SERVO_PIN, LAUNCHER_GATE_CLOSED_DEG);

    printf("Aim & Shoot calibration test started (POT_INVERT=%d)\n", POT_INVERT);
    printf("Potentiometer: GP%u -> Aim Servo: GP%u\n",
           POTENTIOMETER_PIN, AIM_SERVO_PIN);
    printf("Button 1: GP%u -> Gate Servo: GP%u (open=%.0f deg for %u ms, closed=%.0f deg)\n",
           PUSH_BUTTON_1_PIN, GATE_SERVO_PIN,
           LAUNCHER_GATE_OPEN_DEG, LAUNCHER_GATE_OPEN_MS, LAUNCHER_GATE_CLOSED_DEG);

    absolute_time_t next_angle_poll = get_absolute_time();
    absolute_time_t next_angle_keepalive = get_absolute_time();
    absolute_time_t aim_freeze_until = get_absolute_time();
    float last_printed_angle = -10.0f;

    bool prev_btn1 = false;
    bool gate_is_open = false;
    absolute_time_t gate_close_at = nil_time;

    while (true) {
        // Potentiometer -> Aim Servo + terminal readout (frozen while gate servo moves)
        if (!gate_is_open && time_reached(aim_freeze_until) &&
            time_reached(next_angle_poll)) {
            next_angle_poll = make_timeout_time_ms(ANGLE_POLL_MS);

            uint16_t raw = read_pot_averaged();
#if POT_INVERT
            uint16_t mapped_raw = POTENTIOMETER_ADC_MAX - raw;
#else
            uint16_t mapped_raw = raw;
#endif
            float angle = ((float)mapped_raw * 180.0f) / (float)POTENTIOMETER_ADC_MAX;
            servo_set_angle(&aim_servo, angle);

            if (fabsf(angle - last_printed_angle) >= 0.5f ||
                time_reached(next_angle_keepalive)) {
                printf("Aim angle: %5.1f deg (raw=%u)\n", angle, raw);
                last_printed_angle = angle;
                next_angle_keepalive = make_timeout_time_ms(ANGLE_KEEPALIVE_MS);
            }
        }

        // Button 1 rising edge -> open Gate Servo for LAUNCHER_GATE_OPEN_MS
        bool btn1 = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        if (btn1 && !prev_btn1 && !gate_is_open) {
            servo_set_angle(&gate_servo, LAUNCHER_GATE_OPEN_DEG);
            gate_is_open = true;
            gate_close_at = make_timeout_time_ms(LAUNCHER_GATE_OPEN_MS);
            printf("[SHOOT] Gate OPEN (%.0f deg) at aim=%.1f deg\n",
                   LAUNCHER_GATE_OPEN_DEG, servo_get_angle(&aim_servo));
        }
        prev_btn1 = btn1;

        // Auto-close Gate Servo after LAUNCHER_GATE_OPEN_MS
        if (gate_is_open && time_reached(gate_close_at)) {
            servo_set_angle(&gate_servo, LAUNCHER_GATE_CLOSED_DEG);
            gate_is_open = false;
            aim_freeze_until = make_timeout_time_ms(GATE_SETTLE_MS);
            printf("[SHOOT] Gate CLOSED (%.0f deg)\n", LAUNCHER_GATE_CLOSED_DEG);
        }

        sleep_ms(1);
    }
}
