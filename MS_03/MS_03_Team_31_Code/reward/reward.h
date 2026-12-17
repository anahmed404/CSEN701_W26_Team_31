#ifndef REWARD_H
#define REWARD_H

#include <stdbool.h>
#include <stdint.h>

// Subsystem 5: reward box (Servo 3). Change pin before wiring/flash if needed.
// GP13 (PWM Slice 6B) avoids the Slice 7 conflict with PASSIVE_BUZZER_PIN (GP14).
#define REWARD_SERVO_PIN        13
#define REWARD_SERVO_CLOSED_US  1389u // 80 deg (closed)
#define REWARD_SERVO_OPEN_US     667u // 15 deg (open)
#define REWARD_SERVO_MOVE_MS     800u // graceful open/close duration (ms)

typedef enum {
    REWARD_HIT_IGNORED = 0, // already complete, or required hits not set
    REWARD_HIT_COUNTED,
    REWARD_HIT_COMPLETE     // this hit finished the calibration
} Reward_HitResult;

// Called after a counted/complete hit so the web UI can update
// (and show TARGET CALIBRATED when current >= target).
typedef void (*Reward_HitsChangedFn)(uint8_t current, uint8_t target);

void Reward_Init(void);
void Reward_SetHitsChangedCallback(Reward_HitsChangedFn fn);

// D2 from the clue (1–9). Call after the code is accepted.
void Reward_SetRequiredHits(uint8_t required_hits);

void Reward_Reset(void);

// Call once per confirmed target hit (limit switch edge).
Reward_HitResult Reward_RegisterHit(void);

// Non-blocking: closes the reward box after the 2 s open window.
void Reward_Poll(void);

uint8_t Reward_GetHits(void);
uint8_t Reward_GetRequiredHits(void);
bool Reward_IsComplete(void);

#endif
