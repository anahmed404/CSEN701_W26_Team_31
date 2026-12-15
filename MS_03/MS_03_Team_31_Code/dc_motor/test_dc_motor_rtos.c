#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "dc_motor_task.h"
#include "pico/stdlib.h"

static void test_task(void *parameters)
{
    (void)parameters;

    DCMotorTask_SetTarget(40.0f);
    DCMotorStatus status = DC_MOTOR_STATUS_IDLE;
    TickType_t last_send = xTaskGetTickCount();

    while (true) {
        if ((xTaskGetTickCount() - last_send) >= pdMS_TO_TICKS(2000)) {
            DCMotorTask_SubmitDistance(50.0f, true);
            last_send = xTaskGetTickCount();
        }

        while (DCMotorTask_PollStatus(&status)) {
            printf("DC motor status: %d\n", (int)status);
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    if (!DCMotorTask_Init()) {
        printf("DC motor RTOS initialization failed\n");
        return -1;
    }

    BaseType_t result = xTaskCreate(
        test_task,
        "motor_test",
        512,
        NULL,
        2,
        NULL);
    if (result != pdPASS) {
        printf("DC motor test task creation failed\n");
        return -1;
    }

    vTaskStartScheduler();
    for (;;) {}
}
