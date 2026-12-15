#include <stdbool.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "dc_motor.h"
#include "push_button.h"

#define MOTOR_TEST_SPEED_PCT 85

// Direction convention from the MOTOR'S POV (looking from behind the motor
// outward along the shaft — the reverse of looking straight at the front):
//   - Front-view CW  == Motor-POV CCW
//   - Front-view CCW == Motor-POV CW
// Assuming DCMotor_Forward() spins CW when viewed from the front, Motor-POV
// CCW maps to DCMotor_Forward() and Motor-POV CW maps to DCMotor_Backward().
// Flip to 0 if your L298N OUT1/OUT2 motor leads are wired in reverse polarity.
#define MOTOR_POV_CCW_IS_FORWARD 1

typedef enum {
    CMD_STOP = 0,
    CMD_CCW_MOTOR_POV,
    CMD_CW_MOTOR_POV
} MotorCmd;

static void motor_move_ccw_motor_pov(uint32_t speed_pct)
{
#if MOTOR_POV_CCW_IS_FORWARD
    DCMotor_Forward(speed_pct);
#else
    DCMotor_Backward(speed_pct);
#endif
}

static void motor_move_cw_motor_pov(uint32_t speed_pct)
{
#if MOTOR_POV_CCW_IS_FORWARD
    DCMotor_Backward(speed_pct);
#else
    DCMotor_Forward(speed_pct);
#endif
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    DCMotor_Init();
    PushButton_Init();

    printf("DC motor button test started (motor's POV)\n");
    printf("Motor: ENA=GP%u, IN1=GP%u, IN2=GP%u (speed=%u%%)\n",
           DC_MOTOR_PIN_EN, DC_MOTOR_PIN_IN1, DC_MOTOR_PIN_IN2,
           MOTOR_TEST_SPEED_PCT);
    printf("Button 1 (GP%u): hold for CCW (motor's POV)\n", PUSH_BUTTON_1_PIN);
    printf("Button 2 (GP%u): hold for CW  (motor's POV)\n", PUSH_BUTTON_2_PIN);

    MotorCmd active_cmd = CMD_STOP;

    while (true) {
        bool btn1 = PushButton_IsPressed(PUSH_BUTTON_1_PIN);
        bool btn2 = PushButton_IsPressed(PUSH_BUTTON_2_PIN);

        MotorCmd desired_cmd = CMD_STOP;
        if (btn1 && !btn2) {
            desired_cmd = CMD_CCW_MOTOR_POV;
        } else if (btn2 && !btn1) {
            desired_cmd = CMD_CW_MOTOR_POV;
        }

        if (desired_cmd != active_cmd) {
            // Brief stop before reversing direction to avoid L298N current spikes.
            if (active_cmd != CMD_STOP && desired_cmd != CMD_STOP) {
                DCMotor_Stop();
                sleep_ms(10);
            }

            switch (desired_cmd) {
            case CMD_CCW_MOTOR_POV:
                printf("Button 1 pressed -> CCW (motor's POV) at %u%%\n",
                       MOTOR_TEST_SPEED_PCT);
                motor_move_ccw_motor_pov(MOTOR_TEST_SPEED_PCT);
                break;
            case CMD_CW_MOTOR_POV:
                printf("Button 2 pressed -> CW (motor's POV) at %u%%\n",
                       MOTOR_TEST_SPEED_PCT);
                motor_move_cw_motor_pov(MOTOR_TEST_SPEED_PCT);
                break;
            case CMD_STOP:
            default:
                printf("Stop\n");
                DCMotor_Stop();
                break;
            }
            active_cmd = desired_cmd;
        }

        sleep_ms(1);
    }
}
