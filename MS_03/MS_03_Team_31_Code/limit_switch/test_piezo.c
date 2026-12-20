#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"

#define PIEZO_PIN          27u
#define PIEZO_ADC_CHANNEL  1u       /* GP27 = ADC1 */
#define WINDOW_US          500000u  /* 500 ms calm printout window (2 lines/sec) */
#define HIT_HIGHLIGHT      300u     /* highlight peaks >= 300 (~0.24 V) */

int main(void)
{
    stdio_init_all();

    adc_init();
    adc_gpio_init(PIEZO_PIN);
    adc_select_input(PIEZO_ADC_CHANNEL);

    sleep_ms(2000);
    printf("=== Piezo Monitor on GP%u (ADC%u) ===\n", PIEZO_PIN, PIEZO_ADC_CHANNEL);
    printf("Sampling at ~20 kHz, printing every 0.5 s...\n");

    unsigned int hit_num = 0;

    while (true) {
        uint64_t start = time_us_64();
        uint16_t peak = 0;
        uint16_t min_val = 4095;

        while (time_us_64() - start < WINDOW_US) {
            uint16_t sample = adc_read();
            if (sample > peak) peak = sample;
            if (sample < min_val) min_val = sample;
            sleep_us(50);
        }

        float volts = (peak * 3.3f) / 4095.0f;
        uint16_t spread = peak - min_val;

        if (peak >= HIT_HIGHLIGHT) {
            hit_num++;
            printf(">>> HIT #%u | peak=%4u (%.2f V) | min=%4u | spread=%4u <<<\n",
                   hit_num, peak, volts, min_val, spread);
        } else {
            printf("idle       | peak=%4u (%.2f V) | min=%4u | spread=%4u\n",
                   peak, volts, min_val, spread);
        }
    }
}
