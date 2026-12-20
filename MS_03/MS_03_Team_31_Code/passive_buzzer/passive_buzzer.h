#ifndef PASSIVE_BUZZER_H
#define PASSIVE_BUZZER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    PASSIVE_BUZZER_PIN = 14,
    PASSIVE_BUZZER_TONE_HZ = 2000
};

typedef struct {
    uint16_t freq_hz;
    uint16_t play_ms;
    uint16_t rest_ms;
} PassiveBuzzer_Note;

void PassiveBuzzer_Init(void);
void PassiveBuzzer_SetFrequency(uint32_t freq_hz);
void PassiveBuzzer_Start(void);
void PassiveBuzzer_Stop(void);

void PassiveBuzzer_PlayMelody(const PassiveBuzzer_Note *notes, size_t count);
void PassiveBuzzer_PlayHitChime(void);
void PassiveBuzzer_PlayUnderTheSea(void);
void PassiveBuzzer_StopMelody(void);
void PassiveBuzzer_Update(void);
bool PassiveBuzzer_IsPlaying(void);

#endif
