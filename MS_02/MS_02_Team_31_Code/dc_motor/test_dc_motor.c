#include <stdio.h>

#include "pico/stdlib.h"
#include "dc_motor.h"

static void print_step(const char *step, uint32_t percent)
{
    printf("%s: %lu%%\n", step, (unsigned long)percent);
}

static void ramp(const char *direction,
                 void (*set_speed)(uint32_t))
{
    const uint32_t speeds[] = {30u, 45u, 60u, 75u, 90u, 100u};

    printf("\nRamp %s up\n", direction);
    for (uint32_t i = 0; i < 6u; ++i) {
        set_speed(speeds[i]);
        print_step(direction, speeds[i]);
        sleep_ms(500);
    }

    printf("\nRamp %s down\n", direction);
    for (int i = 4; i >= 0; --i) {
        set_speed((uint32_t)speeds[i]);
        print_step(direction, (uint32_t)speeds[i]);
        sleep_ms(500);
    }
    set_speed(30u);
    print_step(direction, 30u);
    sleep_ms(500);
}

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    DCMotor_Init();
    printf("DC motor dummy test started\n");
    printf("ENA=GPIO%u, IN1=GPIO%u, IN2=GPIO%u\n",
           DC_MOTOR_PIN_EN, DC_MOTOR_PIN_IN1, DC_MOTOR_PIN_IN2);

    printf("\nForward ramp 30%% -> 100%% -> 30%%\n");
    DCMotor_Forward(30);
    sleep_ms(500);
    ramp("Forward", DCMotor_SetSpeed);

    DCMotor_Stop();
    print_step("Stop", 0);
    sleep_ms(1000);

    printf("\nBackward ramp 30%% -> 100%% -> 30%%\n");
    DCMotor_Backward(30);
    sleep_ms(500);
    ramp("Backward", DCMotor_SetSpeed);

    DCMotor_Brake();
    print_step("Brake", 100);
    sleep_ms(1500);

    DCMotor_Stop();
    print_step("Stop", 0);

    printf("\nDC motor dummy test complete\n");
    while (true) {
        sleep_ms(1000);
    }
}
