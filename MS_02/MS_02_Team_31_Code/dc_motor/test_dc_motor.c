#include <stdio.h>

#include "pico/stdlib.h"
#include "dc_motor.h"

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    DCMotor_Init();
    printf("DC motor simple slow test started\n");
    printf("ENA=GPIO%u, IN1=GPIO%u, IN2=GPIO%u\n",
           DC_MOTOR_PIN_EN, DC_MOTOR_PIN_IN1, DC_MOTOR_PIN_IN2);

    while (true) {
        printf("Forward 85%% (3s)\n");
        DCMotor_Forward(85);
        sleep_ms(3000);

        printf("Stop (2s)\n");
        DCMotor_Stop();
        sleep_ms(2000);

        printf("Backward 85%% (3s)\n");
        DCMotor_Backward(85);
        sleep_ms(3000);

        printf("Stop (2s)\n");
        DCMotor_Stop();
        sleep_ms(2000);
    }
}
