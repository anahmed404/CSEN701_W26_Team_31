#include <stdio.h>

#include "pico/stdlib.h"
#include "ultrasonic.h"

int main(void)
{
    stdio_init_all();
    sleep_ms(2000);

    Ultrasonic_Init();
    printf("Ultrasonic test started\n");
    printf("TRIG=GPIO%u, ECHO=GPIO%u\n",
           (unsigned)ULTRASONIC_PIN_TRIG, (unsigned)ULTRASONIC_PIN_ECHO);

    while (true) {
        float cm = 0.0f;
        if (Ultrasonic_ReadCm(&cm)) {
            printf("Distance: %.1f cm\n", cm);
        } else {
            printf("Distance: timeout\n");
        }
        sleep_ms(200);
    }
}
