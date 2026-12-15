#ifndef DC_MOTOR_H
#define DC_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

// GPIO pin assignments for the Pico W. Change these before wiring/flash if needed.
// L298 channel: ENA uses PWM; IN1 and IN2 select direction.
// Proposed placeholders: ENA=GPIO18, IN1=GPIO22, IN2=GPIO20.
//
// Wiring:
// - Remove the ENA jumper on the L298 module.
// - Join Pico GND, L298 GND, and 12 V supply GND.
// - Supply the motor only from the L298 12 V input, not from a Pico pin.
// - Do not hold the shaft; stall current can exceed the L298 2 A limit.
#define DC_MOTOR_PIN_EN 18
#define DC_MOTOR_PIN_IN1 22
#define DC_MOTOR_PIN_IN2 20

#ifndef DC_MOTOR_PWM_WRAP
#define DC_MOTOR_PWM_WRAP 255u
#endif

#ifndef DC_MOTOR_PWM_CLKDIV
#define DC_MOTOR_PWM_CLKDIV 24.4f
#endif

#ifndef DC_MOTOR_DIRECTION_DEADTIME_MS
#define DC_MOTOR_DIRECTION_DEADTIME_MS 1u
#endif

typedef enum {
    DC_MOTOR_STATE_STOPPED = 0,
    DC_MOTOR_STATE_FORWARD,
    DC_MOTOR_STATE_BACKWARD,
    DC_MOTOR_STATE_BRAKING
} DCMotor_State;

void DCMotor_Init(void);
void DCMotor_SetSpeed(uint32_t percent);
void DCMotor_Forward(uint32_t percent);
void DCMotor_Backward(uint32_t percent);
void DCMotor_Stop(void);
void DCMotor_Brake(void);

uint32_t DCMotor_GetSpeed(void);
DCMotor_State DCMotor_GetState(void);

#endif
