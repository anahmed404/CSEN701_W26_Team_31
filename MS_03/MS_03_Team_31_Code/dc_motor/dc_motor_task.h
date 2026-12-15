#ifndef DC_MOTOR_TASK_H
#define DC_MOTOR_TASK_H

#include <stdbool.h>

#include "FreeRTOS.h"

#ifndef DC_MOTOR_TASK_STACK_WORDS
#define DC_MOTOR_TASK_STACK_WORDS 512
#endif
#ifndef DC_MOTOR_TASK_PRIORITY
#define DC_MOTOR_TASK_PRIORITY 3
#endif
#ifndef DC_MOTOR_TASK_PERIOD_MS
#define DC_MOTOR_TASK_PERIOD_MS 60
#endif
#ifndef DC_MOTOR_TARGET_TIMEOUT_MS
#define DC_MOTOR_TARGET_TIMEOUT_MS 10000
#endif
#ifndef DC_MOTOR_FORWARD_SPEED_PCT
#define DC_MOTOR_FORWARD_SPEED_PCT 85
#endif
#ifndef DC_MOTOR_BACKWARD_SPEED_PCT
#define DC_MOTOR_BACKWARD_SPEED_PCT 85
#endif

typedef enum {
    DC_MOTOR_STATUS_IDLE = 0,
    DC_MOTOR_STATUS_MOVING,
    DC_MOTOR_STATUS_REACHED,
    DC_MOTOR_STATUS_TIMEOUT,
    DC_MOTOR_STATUS_SENSOR_INVALID,
    DC_MOTOR_STATUS_RESET
} DCMotorStatus;

typedef enum {
    DC_MOTOR_MESSAGE_TARGET = 0,
    DC_MOTOR_MESSAGE_DISTANCE,
    DC_MOTOR_MESSAGE_RESET
} DCMotorMessageType;

typedef struct {
    DCMotorMessageType type;
    float target_distance_cm;
    float current_distance_cm;
    bool sensor_valid;
} DCMotorMessage;

bool DCMotorTask_Init(void);
bool DCMotorTask_SetTarget(float target_distance_cm);
bool DCMotorTask_SubmitDistance(float distance_cm, bool sensor_valid);
bool DCMotorTask_Reset(void);
bool DCMotorTask_PollStatus(DCMotorStatus *status);

#endif
