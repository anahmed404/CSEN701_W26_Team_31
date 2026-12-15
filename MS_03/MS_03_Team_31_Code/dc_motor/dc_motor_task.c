#include "dc_motor_task.h"

#include "dc_motor.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "pico/stdlib.h"

static QueueHandle_t motor_message_queue;
static QueueHandle_t motor_status_queue;

static void publish_status(DCMotorStatus status)
{
    if (motor_status_queue != NULL) {
        (void)xQueueSend(motor_status_queue, &status, 0);
    }
}

static void motor_task(void *parameters)
{
    (void)parameters;

    DCMotorMessage message;
    float target_distance_cm = 0.0f;
    bool positioning_active = false;
    TickType_t deadline_ticks = 0;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period_ticks =
        pdMS_TO_TICKS(DC_MOTOR_TASK_PERIOD_MS);

    publish_status(DC_MOTOR_STATUS_IDLE);

    while (true) {
        while (xQueueReceive(motor_message_queue, &message, 0) == pdTRUE) {
            if (message.type == DC_MOTOR_MESSAGE_RESET) {
                DCMotor_Stop();
                positioning_active = false;
                publish_status(DC_MOTOR_STATUS_RESET);
            } else if (message.type == DC_MOTOR_MESSAGE_TARGET) {
                target_distance_cm = message.target_distance_cm;
                positioning_active = target_distance_cm > 0.0f;
                deadline_ticks =
                    xTaskGetTickCount() +
                    pdMS_TO_TICKS(DC_MOTOR_TARGET_TIMEOUT_MS);
                publish_status(DC_MOTOR_STATUS_MOVING);
            } else if (message.type == DC_MOTOR_MESSAGE_DISTANCE &&
                       positioning_active) {
                if (!message.sensor_valid ||
                    message.current_distance_cm < 0.0f ||
                    message.current_distance_cm > 400.0f) {
                    DCMotor_Stop();
                    positioning_active = false;
                    publish_status(DC_MOTOR_STATUS_SENSOR_INVALID);
                    continue;
                }

                float error =
                    message.current_distance_cm - target_distance_cm;
                if (error < 0.0f) {
                    error = -error;
                }

                if (error <= 1.0f) {
                    DCMotor_Stop();
                    positioning_active = false;
                    publish_status(DC_MOTOR_STATUS_REACHED);
                } else if (message.current_distance_cm >
                           target_distance_cm) {
                    DCMotor_Backward(
                        DC_MOTOR_BACKWARD_SPEED_PCT);
                } else {
                    DCMotor_Forward(
                        DC_MOTOR_FORWARD_SPEED_PCT);
                }
            }
        }

        if (positioning_active &&
            (int32_t)(deadline_ticks - xTaskGetTickCount()) <= 0) {
            DCMotor_Stop();
            positioning_active = false;
            publish_status(DC_MOTOR_STATUS_TIMEOUT);
        }

        vTaskDelayUntil(&last_wake, period_ticks);
    }
}

bool DCMotorTask_Init(void)
{
    if (!DCMotor_Init()) {
        return false;
    }

    motor_message_queue = xQueueCreate(
        8, sizeof(DCMotorMessage));
    motor_status_queue = xQueueCreate(
        8, sizeof(DCMotorStatus));
    if (motor_message_queue == NULL ||
        motor_status_queue == NULL) {
        DCMotor_Stop();
        return false;
    }

    BaseType_t result = xTaskCreate(
        motor_task,
        "dc_motor",
        DC_MOTOR_TASK_STACK_WORDS,
        NULL,
        DC_MOTOR_TASK_PRIORITY,
        NULL);

    return result == pdPASS;
}

bool DCMotorTask_SetTarget(float target_distance_cm)
{
    if (motor_message_queue == NULL ||
        target_distance_cm <= 0.0f ||
        target_distance_cm > 400.0f) {
        return false;
    }

    DCMotorMessage message = {
        .type = DC_MOTOR_MESSAGE_TARGET,
        .target_distance_cm = target_distance_cm,
        .current_distance_cm = 0.0f,
        .sensor_valid = false
    };
    return xQueueSend(
               motor_message_queue,
               &message,
               pdMS_TO_TICKS(20)) == pdTRUE;
}

bool DCMotorTask_SubmitDistance(
    float distance_cm,
    bool sensor_valid)
{
    if (motor_message_queue == NULL) {
        return false;
    }

    DCMotorMessage message = {
        .type = DC_MOTOR_MESSAGE_DISTANCE,
        .target_distance_cm = 0.0f,
        .current_distance_cm = distance_cm,
        .sensor_valid = sensor_valid
    };
    return xQueueSend(
               motor_message_queue,
               &message,
               pdMS_TO_TICKS(20)) == pdTRUE;
}

bool DCMotorTask_Reset(void)
{
    if (motor_message_queue == NULL) {
        return false;
    }

    DCMotorMessage message = {
        .type = DC_MOTOR_MESSAGE_RESET,
        .target_distance_cm = 0.0f,
        .current_distance_cm = 0.0f,
        .sensor_valid = false
    };
    return xQueueSend(
               motor_message_queue,
               &message,
               pdMS_TO_TICKS(20)) == pdTRUE;
}

bool DCMotorTask_PollStatus(DCMotorStatus *status)
{
    if (status == NULL || motor_status_queue == NULL) {
        return false;
    }
    return xQueueReceive(
               motor_status_queue,
               status,
               0) == pdTRUE;
}
