#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "launcher.h"
#include "pico/stdlib.h"
#include "potentiometer.h"
#include "push_button.h"
#include "servo.h"

#define POT_INVERT 1
#define POT_AVG_SAMPLES 16
#define AIM_EMA_ALPHA    0.25f
#define AIM_DEADBAND_DEG 0.8f

enum {
    AIM_SERVO_PIN = 0,       // GP0 (Pin 1), PWM Slice 0A
    GATE_SERVO_PIN = 1,      // GP1 (Pin 2), PWM Slice 0B
    QUEUE_SERVO_PIN = 9,     // GP9 (Pin 12), PWM Slice 4B
    ANGLE_POLL_MS = 100,
    ANGLE_PRINT_MS = 1000,
    GATE_SETTLE_MS = 250     // Ignore pot ADC noise while gate servo finishes moving
};

typedef enum {
    SEQ_IDLE = 0,
    SEQ_QUEUE_DOWN,
    SEQ_SHOOT_OPEN,
    SEQ_SHOOT_SETTLE
} shoot_seq_t;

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
    Servo queue_servo;
    servo_init(&aim_servo, AIM_SERVO_PIN, 90.0f);
    servo_init(&gate_servo, GATE_SERVO_PIN, LAUNCHER_GATE_CLOSED_DEG);
    servo_init(&queue_servo, QUEUE_SERVO_PIN, LAUNCHER_QUEUE_UP_DEG);

    printf("Aim & Shoot calibration test started (POT_INVERT=%d)\n", POT_INVERT);
    printf("Potentiometer: GP%u -> Aim Servo: GP%u\n",
           POTENTIOMETER_PIN, AIM_SERVO_PIN);
    printf("Button 1: GP%u -> Queue Servo: GP%u (up=%.0f deg, down=%.0f deg, settle=%u ms)\n",
           PUSH_BUTTON_1_PIN, QUEUE_SERVO_PIN,
           LAUNCHER_QUEUE_UP_DEG, LAUNCHER_QUEUE_DOWN_DEG,
           LAUNCHER_QUEUE_SETTLE_MS);
    printf("               -> Shoot Servo: GP%u (open=%.0f deg %u ms, closed=%.0f deg, settle=%u ms)\n",
           GATE_SERVO_PIN, LAUNCHER_GATE_OPEN_DEG,
           LAUNCHER_GATE_OPEN_MS, LAUNCHER_GATE_CLOSED_DEG,
           LAUNCHER_GATE_SETTLE_MS);

    absolute_time_t next_angle_poll = get_absolute_time();
    absolute_time_t next_angle_print = get_absolute_time();
    absolute_time_t aim_freeze_until = get_absolute_time();
    bool angle_initialized = false;
    float filtered_angle = 90.0f;
    float applied_angle = 90.0f;

    bool prev_btn1 = false;
    shoot_seq_t seq = SEQ_IDLE;
    absolute_time_t phase_ends_at = nil_time;

    while (true) {
        // Potentiometer -> Aim Servo + terminal readout (frozen while queue/shoot servos move)
        if (seq == SEQ_IDLE && time_reached(aim_freeze_until) &&
            time_reached(next_angle_poll)) {
            next_angle_poll = make_timeout_time_ms(ANGLE_POLL_MS);

            uint16_t raw = read_pot_averaged();
#if POT_INVERT
            uint16_t mapped_raw = POTENTIOMETER_ADC_MAX - raw;
#else
            uint16_t mapped_raw = raw;
#endif
            float raw_angle = ((float)mapped_raw * 180.0f) / (float)POTENTIOMETER_ADC_MAX;
            if (!angle_initialized) {
                filtered_angle = raw_angle;
                applied_angle = raw_angle;
                angle_initialized = true;
                servo_set_angle(&aim_servo, applied_angle);
            } else {
                filtered_angle += AIM_EMA_ALPHA * (raw_angle - filtered_angle);
                if (fabsf(filtered_angle - applied_angle) >= AIM_DEADBAND_DEG) {
                    applied_angle = filtered_angle;
                    servo_set_angle(&aim_servo, applied_angle);
                }
            }

            if (time_reached(next_angle_print)) {
                printf("Aim angle: %5.1f deg (raw=%u)\n", applied_angle, raw);
                next_angle_print = make_timeout_time_ms(ANGLE_PRINT_MS);
            }
        }

        // Button 1 rising edge -> 1) queue DOWN, 2) shoot OPEN/CLOSE, 3) queue UP
        bool btn1 = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        if (btn1 && !prev_btn1 && seq == SEQ_IDLE) {
            servo_set_angle(&gate_servo, LAUNCHER_GATE_CLOSED_DEG);
            servo_set_angle(&queue_servo, LAUNCHER_QUEUE_DOWN_DEG);
            seq = SEQ_QUEUE_DOWN;
            phase_ends_at = make_timeout_time_ms(LAUNCHER_QUEUE_SETTLE_MS);
            printf("[QUEUE] DOWN (%.0f deg) at aim=%.1f deg\n",
                   LAUNCHER_QUEUE_DOWN_DEG, servo_get_angle(&aim_servo));
        }
        prev_btn1 = btn1;

        if (seq != SEQ_IDLE && time_reached(phase_ends_at)) {
            switch (seq) {
            case SEQ_QUEUE_DOWN:
                servo_set_angle(&gate_servo, LAUNCHER_GATE_OPEN_DEG);
                seq = SEQ_SHOOT_OPEN;
                phase_ends_at = make_timeout_time_ms(LAUNCHER_GATE_OPEN_MS);
                printf("[SHOOT] Gate OPEN (%.0f deg)\n", LAUNCHER_GATE_OPEN_DEG);
                break;

            case SEQ_SHOOT_OPEN:
                servo_set_angle(&gate_servo, LAUNCHER_GATE_CLOSED_DEG);
                seq = SEQ_SHOOT_SETTLE;
                phase_ends_at = make_timeout_time_ms(LAUNCHER_GATE_SETTLE_MS);
                printf("[SHOOT] Gate CLOSED (%.0f deg)\n", LAUNCHER_GATE_CLOSED_DEG);
                break;

            case SEQ_SHOOT_SETTLE:
                servo_set_angle(&queue_servo, LAUNCHER_QUEUE_UP_DEG);
                seq = SEQ_IDLE;
                aim_freeze_until = make_timeout_time_ms(GATE_SETTLE_MS);
                printf("[QUEUE] UP (%.0f deg)\n", LAUNCHER_QUEUE_UP_DEG);
                break;

            case SEQ_IDLE:
            default:
                break;
            }
        }

        sleep_ms(1);
    }
}
