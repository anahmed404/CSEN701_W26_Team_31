/**
 * launcher.c - Subsystem 4: Launcher Actuation & Feedback
 * See launcher.h for the design.
 */
#include "launcher.h"

#include <stddef.h>
#include "pico/stdlib.h"

/* Aim angle (Servo 1) that points at each tunnel, index 0 = tunnel 1.
 * PLACEHOLDERS - measure these on the physical build and update with
 * launcher_set_tunnel_angle() or by editing this table. */
static float tunnel_angle[LAUNCHER_NUM_TUNNELS] = {
    30.0f, 50.0f, 70.0f, 90.0f, 110.0f, 130.0f, 150.0f
};

static launcher_config_t cfg;
static launcher_state_t  state = LAUNCHER_DISARMED;
static uint8_t  tunnel   = 0;      /* 1..7, 0 = none */
static uint8_t  required = 0;      /* D2 */
static uint8_t  hits     = 0;

static bool     gate_is_open   = false;
static uint32_t gate_close_at  = 0;   /* ms timestamp */
static uint32_t window_ends_at = 0;   /* ms timestamp */

/* Limit switch debounce */
static bool     sw_stable     = false;  /* debounced state */
static bool     sw_last_raw   = false;
static uint32_t sw_changed_at = 0;

static uint32_t now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

/* true once 'now' has reached 'deadline' (safe across 32-bit wrap) */
static bool reached(uint32_t now, uint32_t deadline) {
    return (int32_t)(now - deadline) >= 0;
}

static void close_gate(void) {
    servo_set_angle(cfg.gate, LAUNCHER_GATE_CLOSED_DEG);
    gate_is_open = false;
}

/* Returns true exactly once per debounced press (rising edge). */
static bool switch_pressed_edge(uint32_t now) {
    if (cfg.hit_switch_pressed == NULL) return false;
    bool raw = cfg.hit_switch_pressed();
    if (raw != sw_last_raw) {
        sw_last_raw = raw;
        sw_changed_at = now;
    }
    if (raw != sw_stable && (now - sw_changed_at) >= LAUNCHER_DEBOUNCE_MS) {
        sw_stable = raw;
        return sw_stable;          /* edge to pressed */
    }
    return false;
}

void launcher_init(const launcher_config_t *config) {
    cfg = *config;
    state = LAUNCHER_DISARMED;
    tunnel = required = hits = 0;
    sw_stable = sw_last_raw = (cfg.hit_switch_pressed ? cfg.hit_switch_pressed() : false);
    sw_changed_at = now_ms();
    close_gate();
}

bool launcher_arm(uint8_t tunnel_index, uint8_t hits_required) {
    if (tunnel_index < 1 || tunnel_index > LAUNCHER_NUM_TUNNELS) return false;
    if (hits_required < 1 || hits_required > 9) return false;
    tunnel = tunnel_index;
    required = hits_required;
    hits = 0;
    close_gate();
    state = LAUNCHER_READY;
    return true;
}

float launcher_get_target_angle(void) {
    return tunnel ? tunnel_angle[tunnel - 1] : 0.0f;
}

bool launcher_is_aligned(void) {
    if (tunnel == 0) return false;
    float err = servo_get_angle(cfg.aim) - launcher_get_target_angle();
    if (err < 0) err = -err;
    return err <= LAUNCHER_ALIGN_TOL_DEG;
}

shoot_result_t launcher_shoot(float *error_deg) {
    if (error_deg) {
        *error_deg = tunnel ? servo_get_angle(cfg.aim) - launcher_get_target_angle() : 0.0f;
    }
    switch (state) {
        case LAUNCHER_DISARMED:    return SHOOT_NOT_ARMED;
        case LAUNCHER_SHOT_ACTIVE: return SHOOT_BUSY;
        case LAUNCHER_COMPLETE:    return SHOOT_ALREADY_COMPLETE;
        case LAUNCHER_READY:       break;
    }
    if (!launcher_is_aligned()) return SHOOT_MISALIGNED;

    uint32_t now = now_ms();
    servo_set_angle(cfg.gate, LAUNCHER_GATE_OPEN_DEG);
    gate_is_open   = true;
    gate_close_at  = now + LAUNCHER_GATE_OPEN_MS;
    window_ends_at = now + LAUNCHER_HIT_WINDOW_MS;
    state = LAUNCHER_SHOT_ACTIVE;
    return SHOOT_ACCEPTED;
}

void launcher_update(void) {
    uint32_t now = now_ms();

    /* Gate closes on its own timer, whatever else is happening. */
    if (gate_is_open && reached(now, gate_close_at)) {
        close_gate();
    }

    /* Always run the debouncer so its state stays current,
     * but only COUNT presses while a shot is active. */
    bool pressed = switch_pressed_edge(now);

    if (state != LAUNCHER_SHOT_ACTIVE) return;

    if (pressed) {
        hits++;
        if (cfg.on_hit) cfg.on_hit(hits, required);
        if (hits >= required) {
            state = LAUNCHER_COMPLETE;
            if (cfg.on_complete) cfg.on_complete();
        } else {
            state = LAUNCHER_READY;
        }
    } else if (reached(now, window_ends_at)) {
        state = LAUNCHER_READY;
        if (cfg.on_miss) cfg.on_miss();
    }
}

void launcher_reset(void) {
    close_gate();
    tunnel = required = hits = 0;
    state = LAUNCHER_DISARMED;
}

bool launcher_set_tunnel_angle(uint8_t tunnel_index, float angle_deg) {
    if (tunnel_index < 1 || tunnel_index > LAUNCHER_NUM_TUNNELS) return false;
    if (angle_deg < SERVO_MIN_ANGLE || angle_deg > SERVO_MAX_ANGLE) return false;
    tunnel_angle[tunnel_index - 1] = angle_deg;
    return true;
}

launcher_state_t launcher_get_state(void)    { return state; }
uint8_t          launcher_get_hits(void)     { return hits; }
uint8_t          launcher_get_required(void) { return required; }
uint8_t          launcher_get_tunnel(void)   { return tunnel; }

const char *launcher_state_str(launcher_state_t s) {
    switch (s) {
        case LAUNCHER_DISARMED:    return "DISARMED";
        case LAUNCHER_READY:       return "READY";
        case LAUNCHER_SHOT_ACTIVE: return "SHOT_ACTIVE";
        case LAUNCHER_COMPLETE:    return "COMPLETE";
    }
    return "?";
}

const char *launcher_shoot_result_str(shoot_result_t r) {
    switch (r) {
        case SHOOT_ACCEPTED:         return "Ball released";
        case SHOOT_NOT_ARMED:        return "Not ready: enter the clue first";
        case SHOOT_BUSY:             return "Wait: previous shot in progress";
        case SHOOT_MISALIGNED:       return "Not aligned: gate stays closed";
        case SHOOT_ALREADY_COMPLETE: return "Target already calibrated";
    }
    return "?";
}
