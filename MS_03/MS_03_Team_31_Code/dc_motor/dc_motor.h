#ifndef DC_MOTOR_H
#define DC_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

// Board wiring: change these values only.
// L298 channel: ENA uses PWM; IN1 and IN2 select direction.
#ifndef DC_MOTOR_PIN_EN
#define DC_MOTOR_PIN_EN 18
#endif
#ifndef DC_MOTOR_PIN_IN1
#define DC_MOTOR_PIN_IN1 22
#endif
#ifndef DC_MOTOR_PIN_IN2
#define DC_MOTOR_PIN_IN2 20
#endif
#ifndef DC_MOTOR_PWM_WRAP
#define DC_MOTOR_PWM_WRAP 255u
#endif
#ifndef DC_MOTOR_PWM_CLKDIV
#define DC_MOTOR_PWM_CLKDIV 24.4f
#endif
#ifndef DC_MOTOR_DIRECTION_CHANGE_DELAY_MS
#define DC_MOTOR_DIRECTION_CHANGE_DELAY_MS 1u
#endif

typedef enum {
    DC_MOTOR_STATE_STOPPED = 0,
    DC_MOTOR_STATE_FORWARD,
    DC_MOTOR_STATE_BACKWARD,
    DC_MOTOR_STATE_BRAKING
} DCMotor_State;

bool DCMotor_Init(void);
void DCMotor_SetSpeed(uint32_t percent);
void DCMotor_Forward(uint32_t percent);
void DCMotor_Backward(uint32_t percent);
void DCMotor_Stop(void);
void DCMotor_Brake(void);

uint32_t DCMotor_GetSpeed(void);
DCMotor_State DCMotor_GetState(void);

#endif
