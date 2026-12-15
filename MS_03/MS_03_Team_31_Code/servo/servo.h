/**
 * servo.h - Hobby servo driver (SG90 / MG90) for the Raspberry Pi Pico W
 *
 * CSEN701 - Remote Ballistic Calibrator
 * Used by:
 *   Servo 1 (MG90) - launcher aim, follows the potentiometer (0..180 deg)
 *   Servo 2 (SG90) - ball release gate (0 = closed, 90 = open)
 *   Servo 3 (SG90) - reward box lid   (0 = closed, 90 = open)
 *
 * How a servo is controlled:
 *   The servo expects a pulse every 20 ms (50 Hz). The WIDTH of each pulse
 *   sets the angle: ~0.5 ms -> 0 deg, ~1.5 ms -> 90 deg, ~2.5 ms -> 180 deg.
 *   This driver configures one PWM channel per servo so the hardware produces
 *   that pulse train on its own; the CPU only changes the pulse width.
 *
 * IMPORTANT for teammates:
 *   Two GPIOs share one PWM "slice" (slice = (gpio >> 1) & 7). A servo slice is
 *   locked to 50 Hz, so do NOT use the other pin of a servo's slice for a PWM
 *   signal with a different frequency (buzzer tones, motor PWM, LED dimming).
 */
#ifndef SERVO_H
#define SERVO_H

#include <stdbool.h>
#include <stdint.h>
#include "pico/stdlib.h"

/* Default pulse limits (microseconds). Fine-tune per servo with
 * servo_set_pulse_range() after testing, if a servo buzzes at the ends
 * or does not reach the full 0..180 range. */
#define SERVO_DEFAULT_MIN_US   500u    /* pulse for   0 deg */
#define SERVO_DEFAULT_MAX_US  2500u    /* pulse for 180 deg */
#define SERVO_PERIOD_US      20000u    /* 20 ms period = 50 Hz */

#define SERVO_MIN_ANGLE   0.0f
#define SERVO_MAX_ANGLE 180.0f

typedef struct {
    uint     pin;       /* GPIO connected to the servo signal (orange/yellow) wire */
    uint     slice;     /* PWM slice that drives this pin */
    uint     channel;   /* PWM channel (A or B) inside the slice */
    uint16_t min_us;    /* pulse width for 0 deg */
    uint16_t max_us;    /* pulse width for 180 deg */
    float    angle;     /* last commanded angle (deg) */
    bool     enabled;   /* true while pulses are being sent */
} Servo;

/**
 * Configure a GPIO as a servo output (50 Hz PWM) and move to start_angle.
 * Safe to call for two servos that share the same PWM slice.
 */
void servo_init(Servo *s, uint pin, float start_angle);

/**
 * Change the pulse limits used for 0 and 180 deg (calibration).
 * The current angle is re-applied with the new limits.
 */
void servo_set_pulse_range(Servo *s, uint16_t min_us, uint16_t max_us);

/**
 * Command an angle in degrees. Values outside 0..180 are clamped.
 * Non-blocking: returns immediately, the servo moves on its own.
 */
void servo_set_angle(Servo *s, float angle);

/** Last commanded angle in degrees (the servo has no position feedback). */
float servo_get_angle(const Servo *s);

/**
 * Move gradually to target_angle, waiting ms_per_degree between 1-degree
 * steps. BLOCKING - intended for tests/demos and slow lid movements.
 * Larger ms_per_degree = slower movement.
 */
void servo_move_smooth(Servo *s, float target_angle, uint32_t ms_per_degree);

/**
 * Send a raw pulse width in microseconds (clamped to 400..2600 us).
 * Used for calibration to find a servo's real min/max pulse.
 */
void servo_write_us(Servo *s, uint16_t pulse_us);

/** Stop sending pulses: the servo goes limp (saves power, stops jitter). */
void servo_disable(Servo *s);

/** Resume sending pulses at the last commanded angle. */
void servo_enable(Servo *s);

#endif /* SERVO_H */
