#ifndef PASSIVE_BUZZER_H
#define PASSIVE_BUZZER_H

#include <stdint.h>

enum {
    PASSIVE_BUZZER_PIN = 14,
    PASSIVE_BUZZER_TONE_HZ = 2000
};

void PassiveBuzzer_Init(void);
void PassiveBuzzer_SetFrequency(uint32_t freq_hz);
void PassiveBuzzer_Start(void);
void PassiveBuzzer_Stop(void);

#endif
