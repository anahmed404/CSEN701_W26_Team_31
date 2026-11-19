#include <stdio.h>

#include "pico/stdlib.h"
#include "potentiometer.h"

int main(void)
{
    stdio_init_all();
    Potentiometer_Init();

    while (true) {
        uint16_t reading = Potentiometer_ReadRaw();
        printf("Pot GP%u: %4u / %u (%3u%%)\n",
               (unsigned)POTENTIOMETER_PIN, (unsigned)reading,
               (unsigned)POTENTIOMETER_ADC_MAX, Potentiometer_ToPercent(reading));
        sleep_ms(250);
    }
}
