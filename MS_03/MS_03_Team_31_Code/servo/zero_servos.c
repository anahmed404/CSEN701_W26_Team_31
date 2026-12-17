#include <stdio.h>
#include "pico/stdlib.h"
#include "servo.h"

enum {
    SERVO1_AIM_PIN = 0,     // GP0 (Pin 1)
    SERVO2_GATE_PIN = 1,    // GP1 (Pin 2)
    SERVO3_REWARD_PIN = 13, // GP13 (Pin 17)
    SERVO4_QUEUE_PIN = 9    // GP9 (Pin 12)
};

int main(void)
{
    stdio_init_all();

    Servo s1, s2, s3, s4;
    servo_init(&s1, SERVO1_AIM_PIN, 0.0f);
    servo_init(&s2, SERVO2_GATE_PIN, 0.0f);
    servo_init(&s3, SERVO3_REWARD_PIN, 0.0f); // 500 us = REWARD_SERVO_CLOSED_US
    servo_init(&s4, SERVO4_QUEUE_PIN, 0.0f);

    sleep_ms(2000);
    printf("All servos held at home/zero position (GP0=0 deg, GP1=0 deg, GP13=closed, GP9=0 deg).\n");

    while (true) {
        tight_loop_contents();
    }
}
