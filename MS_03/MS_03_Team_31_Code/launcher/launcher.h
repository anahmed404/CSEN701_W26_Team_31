/**
 * launcher.h - Subsystem 4: Launcher Actuation & Feedback
 *
 * CSEN701 - Remote Ballistic Calibrator
 * Owner: Abdelrahman
 *
 * Responsibilities:
 *   1. When SHOOT is requested, check that Servo 1 (aim) is within
 *      +/-1 deg of the target tunnel's angle.
 *   2. If aligned: open Servo 2 (gate) to 90 deg, then close it to 0 deg
 *      after a short time so only one ball rolls out.
 *   3. Watch the limit switch (debounced). A press during the shot window
 *      counts as a hit -> chime + hit count update (via callbacks).
 *   4. When hits reach the required number (D2), report completion so
 *      Subsystem 5 can release the reward.
 *
 * Non-blocking design: call launcher_update() on every main-loop pass.
 * Nothing in this module sleeps, so Subsystem 3 (aim sync) and the web
 * server keep running at the same time.
 *
 * Integration (who calls what):
 *   Subsystem 2 (target positioning) -> launcher_arm(D1, D2) when the plate is in place
 *   Web interface "SHOOT" button      -> launcher_shoot()
 *   Reset button                      -> launcher_reset()
 *   on_hit callback                   -> buzzer chime + web hit count
 *   on_complete callback              -> Subsystem 5 (reward release)
 *
 * State machine (matches the Stateflow "Launcher" region):
 *
 *   DISARMED --arm()--> READY --shoot() [aligned]--> SHOT_ACTIVE
 *                         ^                              |
 *                         |   hit (hits < D2)            |
 *                         +------ or window timeout -----+
 *                                                        | hit (hits == D2)
 *                                                        v
 *                                                     COMPLETE
 */
#ifndef LAUNCHER_H
#define LAUNCHER_H

#include <stdbool.h>
#include <stdint.h>
#include "servo.h"

/* ---- Tunable constants (adjust on the real build) ---------------------- */
#define LAUNCHER_NUM_TUNNELS        7
#define LAUNCHER_ALIGN_TOL_DEG      1.0f   /* +/-1 deg alignment rule */
#define LAUNCHER_QUEUE_UP_DEG       0.0f   /* queuing servo UP (resting/staging) */
#define LAUNCHER_QUEUE_DOWN_DEG    90.0f   /* queuing servo DOWN (blocking next ball) */
#define LAUNCHER_QUEUE_SETTLE_MS  250u     /* wait for queue arm to go down before shoot */
#define LAUNCHER_GATE_OPEN_DEG     90.0f   /* shooting servo open angle */
#define LAUNCHER_GATE_CLOSED_DEG   12.0f   /* shooting servo closed angle */
#define LAUNCHER_GATE_OPEN_MS     250u     /* time shooting servo stays open */
#define LAUNCHER_GATE_SETTLE_MS   250u     /* wait for shoot gate to close before queue goes up */
#define LAUNCHER_HIT_WINDOW_MS   5000u     /* time for the ball to reach target */
#define LAUNCHER_DEBOUNCE_MS        0u     /* limit switch already hardware-latched/debounced */

typedef enum {
    LAUNCHER_DISARMED = 0,   /* no target set yet (before clue / after reset) */
    LAUNCHER_READY,          /* target set, waiting for SHOOT */
    LAUNCHER_SHOT_ACTIVE,    /* ball released, waiting for hit or timeout */
    LAUNCHER_COMPLETE        /* required hits reached */
} launcher_state_t;

typedef enum {
    SHOOT_ACCEPTED = 0,      /* gate opened, ball released */
    SHOOT_NOT_ARMED,         /* no target yet */
    SHOOT_BUSY,              /* previous shot still in progress */
    SHOOT_MISALIGNED,        /* aim not within +/-1 deg -> gate stays closed */
    SHOOT_ALREADY_COMPLETE   /* calibration already finished */
} shoot_result_t;

typedef struct {
    Servo *aim;                                   /* Servo 1 (read its angle) */
    Servo *gate;                                  /* Servo 2 (shooting gate) */
    Servo *queue;                                 /* Servo 4 (queuing gate; optional, NULL = single-gate) */

    /* Raw limit switch read: return true while pressed. (Omar's driver) */
    bool (*hit_switch_pressed)(void);

    /* Optional callbacks - any may be NULL. */
    void (*on_hit)(uint8_t hits, uint8_t required);  /* chime + web update */
    void (*on_miss)(void);                           /* window expired */
    void (*on_complete)(void);                       /* -> Subsystem 5 */
} launcher_config_t;

/** Set up the module. Closes the gate. Starts DISARMED. */
void launcher_init(const launcher_config_t *cfg);

/**
 * Arm with the clue values: tunnel index D1 (1..7) and required hits D2 (1..9).
 * Returns false (and stays as it was) if a value is out of range.
 */
bool launcher_arm(uint8_t tunnel_index, uint8_t hits_required);

/**
 * Handle a SHOOT request. If error_deg is not NULL it receives
 * (aim angle - target angle), useful for showing "off by X deg" on the web.
 */
shoot_result_t launcher_shoot(float *error_deg);

/** Call every main-loop pass. Handles gate timing and hit detection. */
void launcher_update(void);

/** Close gate, clear hit counter, go back to DISARMED (Reset button). */
void launcher_reset(void);

/** Set the aim angle that points at a tunnel (measure on the real build). */
bool launcher_set_tunnel_angle(uint8_t tunnel_index, float angle_deg);

/* ---- Getters ------------------------------------------------------------ */
launcher_state_t launcher_get_state(void);
uint8_t          launcher_get_hits(void);
uint8_t          launcher_get_required(void);
uint8_t          launcher_get_tunnel(void);
float            launcher_get_target_angle(void);   /* 0 if disarmed */
bool             launcher_is_aligned(void);

const char *launcher_state_str(launcher_state_t s);
const char *launcher_shoot_result_str(shoot_result_t r);

#endif /* LAUNCHER_H */
