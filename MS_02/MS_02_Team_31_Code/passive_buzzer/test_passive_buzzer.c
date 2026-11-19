#include <stdio.h>

#include "pico/stdlib.h"
#include "passive_buzzer.h"

int main(void)
{
    stdio_init_all();
    PassiveBuzzer_Init();
    sleep_ms(2000);

    while (true) {
        printf("Buzzer on GP%u, %u Hz\n",
               (unsigned)PASSIVE_BUZZER_PIN, (unsigned)PASSIVE_BUZZER_TONE_HZ);
        PassiveBuzzer_Start();
        sleep_ms(200);
        PassiveBuzzer_Stop();
        sleep_ms(1800);
    }
}
