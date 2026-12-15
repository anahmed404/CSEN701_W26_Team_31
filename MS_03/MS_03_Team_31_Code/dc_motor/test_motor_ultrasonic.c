#include <stdbool.h>
#include <stdio.h>

#include "dc_motor.h"
#include "pico/stdlib.h"
#include "push_button.h"
#include "ultrasonic.h"

#define MOTOR_TEST_SPEED_PCT 85
#define ULTRA_POLL_MS 1000

typedef enum {
    CMD_STOP = 0,
    CMD_FRONT,
    CMD_BACK
} MotorCmd;

static const char *cmd_str(MotorCmd cmd)
{
    switch (cmd) {
    case CMD_FRONT:
        return "FRONT";
    case CMD_BACK:
        return "BACK";
    case CMD_STOP:
    default:
        return "STOP";
    }
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    DCMotor_Init();
    PushButton_Init();
    Ultrasonic_Init();

    printf("Motor + Ultrasonic calibration test started\n");
    printf("Motor: ENA=GP%u, IN1=GP%u, IN2=GP%u (speed=%u%%)\n",
           DC_MOTOR_PIN_EN, DC_MOTOR_PIN_IN1, DC_MOTOR_PIN_IN2,
           MOTOR_TEST_SPEED_PCT);
    printf("Ultrasonic: TRIG=GP%u, ECHO=GP%u (every %u ms)\n",
           (unsigned)ULTRASONIC_PIN_TRIG, (unsigned)ULTRASONIC_PIN_ECHO,
           (unsigned)ULTRA_POLL_MS);
    printf("Button 1 (GP%u): hold for FRONT (CCW motor POV)\n", PUSH_BUTTON_1_PIN);
    printf("Button 2 (GP%u): hold for BACK  (CW  motor POV)\n", PUSH_BUTTON_2_PIN);

    MotorCmd active_cmd = CMD_STOP;
    absolute_time_t next_ultra_poll = get_absolute_time();

    while (true) {
        bool btn1 = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        bool btn2 = PushButton_IsPressed(PUSH_BUTTON_2_PIN);

        MotorCmd desired_cmd = CMD_STOP;
        if (btn1 && !btn2) {
            desired_cmd = CMD_FRONT;
        } else if (btn2 && !btn1) {
            desired_cmd = CMD_BACK;
        }

        if (desired_cmd != active_cmd) {
            if (active_cmd != CMD_STOP && desired_cmd != CMD_STOP) {
                DCMotor_Stop();
                sleep_ms(10);
            }

            switch (desired_cmd) {
            case CMD_FRONT:
                DCMotor_Forward(MOTOR_TEST_SPEED_PCT);
                printf("[MOTOR] FRONT (%u%%)\n", MOTOR_TEST_SPEED_PCT);
                break;
            case CMD_BACK:
                DCMotor_Backward(MOTOR_TEST_SPEED_PCT);
                printf("[MOTOR] BACK (%u%%)\n", MOTOR_TEST_SPEED_PCT);
                break;
            case CMD_STOP:
            default:
                DCMotor_Stop();
                printf("[MOTOR] STOP\n");
                break;
            }
            active_cmd = desired_cmd;
        }

        if (time_reached(next_ultra_poll)) {
            next_ultra_poll = make_timeout_time_ms(ULTRA_POLL_MS);
            float cm = 0.0f;
            if (Ultrasonic_ReadCm(&cm)) {
                printf("Distance: %5.1f cm  [%s]\n", cm, cmd_str(active_cmd));
            } else {
                printf("Distance: timeout   [%s]\n", cmd_str(active_cmd));
            }
        }

        sleep_ms(1);
    }
}
