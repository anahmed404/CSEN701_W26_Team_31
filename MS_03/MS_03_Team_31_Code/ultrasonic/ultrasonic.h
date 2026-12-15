#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdbool.h>

// HC-SR04 on Pico W. Change these before wiring/flash if needed.
// Proposed placeholders: TRIG=GPIO16, ECHO=GPIO17.
//
// Wiring:
// - TRIG to ULTRASONIC_PIN_TRIG
// - ECHO to ULTRASONIC_PIN_ECHO (3.3 V tolerant; use a divider if the module is 5 V)
// - VCC to 5 V (or 3.3 V if the module supports it), GND to Pico GND
#define ULTRASONIC_PIN_TRIG 16
#define ULTRASONIC_PIN_ECHO 17
#define ULTRASONIC_DEFAULT_TOLERANCE_CM 1.0f

void Ultrasonic_Init(void);

// Blocking single-shot read. Returns true and writes centimeters on success.
// Returns false on timeout or invalid echo.
bool Ultrasonic_ReadCm(float *distance_cm);

// Description: target distance verification within ±tolerance_cm (default 1 cm).
// Returns false on sensor timeout as well as out-of-tolerance.
bool Ultrasonic_IsWithinTolerance(float target_cm, float tolerance_cm);

#endif
