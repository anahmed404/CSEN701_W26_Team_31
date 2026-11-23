#include <stdio.h>
#include "pico/stdlib.h"
#include "servo.h"

enum {
    SERVO1_AIM_PIN = 0,     // GP0 (Pin 1)
    SERVO2_GATE_PIN = 1,    // GP1 (Pin 2)
    SERVO3_REWARD_PIN = 13  // GP13 (Pin 17)
};

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    Servo s1, s2, s3;
    servo_init(&s1, SERVO1_AIM_PIN, 90.0f);
    servo_init(&s2, SERVO2_GATE_PIN, 0.0f);
    servo_init(&s3, SERVO3_REWARD_PIN, 0.0f);

    printf("Servo independent test started (GP0, GP1, GP13)\n");

    while (true) {
        printf("\n--- Testing Servo 1 (Aim, GP0) ---\n");
        printf("Servo 1 -> 0 deg\n");
        servo_set_angle(&s1, 0.0f);
        sleep_ms(1500);
        printf("Servo 1 -> 90 deg\n");
        servo_set_angle(&s1, 90.0f);
        sleep_ms(1500);
        printf("Servo 1 -> 180 deg\n");
        servo_set_angle(&s1, 180.0f);
        sleep_ms(1500);
        printf("Servo 1 -> 90 deg\n");
        servo_set_angle(&s1, 90.0f);
        sleep_ms(1500);

        printf("\n--- Testing Servo 2 (Gate, GP1) ---\n");
        printf("Servo 2 -> 90 deg (OPEN)\n");
        servo_set_angle(&s2, 90.0f);
        sleep_ms(1500);
        printf("Servo 2 -> 0 deg (CLOSED)\n");
        servo_set_angle(&s2, 0.0f);
        sleep_ms(1500);

        printf("\n--- Testing Servo 3 (Reward, GP13) ---\n");
        printf("Servo 3 -> 90 deg (OPEN)\n");
        servo_set_angle(&s3, 90.0f);
        sleep_ms(1500);
        printf("Servo 3 -> 0 deg (CLOSED)\n");
        servo_set_angle(&s3, 0.0f);
        sleep_ms(1500);
    }
}
