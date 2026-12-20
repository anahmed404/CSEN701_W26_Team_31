#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "potentiometer.h"
#include "servo.h"

#define POT_INVERT 0
#define AIM_SERVO_PIN 0

int main(void)
{
    stdio_init_all();
    sleep_ms(2500);

    Potentiometer_Init();
    Servo aim_servo;
    servo_init(&aim_servo, AIM_SERVO_PIN, 90.0f);

    printf("\n=== AIM SERVO FULL DIAGNOSTIC ===\n");
    printf("PHASE 1: Pot-FREE smooth sweep (60 -> 120 -> 60 deg)\n");
    printf("Watch the servo: if it jerks during PHASE 1, it is servo/power (NOT pot).\n");
    fflush(stdout);
    sleep_ms(800);

    /* Phase 1: Pure PWM sweep without touching ADC */
    for (int a = 90; a >= 60; a -= 2) {
        servo_set_angle(&aim_servo, (float)a);
        sleep_ms(40);
    }
    sleep_ms(400);
    for (int a = 60; a <= 120; a += 2) {
        servo_set_angle(&aim_servo, (float)a);
        sleep_ms(40);
    }
    sleep_ms(400);
    for (int a = 120; a >= 60; a -= 2) {
        servo_set_angle(&aim_servo, (float)a);
        sleep_ms(40);
    }
    sleep_ms(400);
    printf("PHASE 1 DONE.\n\n");

    printf("PHASE 2: Live Potentiometer + Servo trace (turn the knob slowly now!)\n");
    printf("Format: t_ms | min..max (spread) avg | angle | delta | FLAG\n");
    fflush(stdout);

    uint16_t prev_avg = Potentiometer_ReadRaw();
    int prev_dir = 0; /* -1, 0, +1 */
    uint32_t sample_idx = 0;

    while (true) {
        uint16_t min_v = 4095;
        uint16_t max_v = 0;
        uint32_t sum = 0;
        const int N = 16;

        for (int i = 0; i < N; i++) {
            uint16_t v = Potentiometer_ReadRaw();
            if (v < min_v) min_v = v;
            if (v > max_v) max_v = v;
            sum += v;
        }
        uint16_t avg = (uint16_t)(sum / N);
        uint16_t spread = max_v - min_v;
        int32_t delta = (int32_t)avg - (int32_t)prev_avg;

#if POT_INVERT
        uint16_t mapped = POTENTIOMETER_ADC_MAX - avg;
#else
        uint16_t mapped = avg;
#endif
        float servo_ang = ((float)mapped * 180.0f) / (float)POTENTIOMETER_ADC_MAX;
        float disp_ang = 180.0f - servo_ang;
        servo_set_angle(&aim_servo, servo_ang);

        int dir = (delta > 15) ? 1 : (delta < -15 ? -1 : 0);
        bool glitch = (spread > 120) || (delta > 150) || (delta < -150) ||
                      (dir != 0 && prev_dir != 0 && dir != prev_dir && (delta > 35 || delta < -35));

        if (glitch || (sample_idx % 5 == 0)) {
            uint32_t t_ms = to_ms_since_boot(get_absolute_time());
            printf("%6lu ms | %4u..%4u (sp=%4u) avg=%4u | %5.1f deg | d=%+5ld %s\n",
                   (unsigned long)t_ms, min_v, max_v, spread, avg,
                   disp_ang, (long)delta,
                   glitch ? "<-- SPIKE/REVERSAL!" : "");
        }

        if (dir != 0) {
            prev_dir = dir;
        }
        prev_avg = avg;
        sample_idx++;
        sleep_ms(40);
    }
}
