#ifndef POTENTIOMETER_H
#define POTENTIOMETER_H

#include <stdint.h>

enum {
    POTENTIOMETER_PIN = 26,
    POTENTIOMETER_ADC_MAX = 4095
};

void Potentiometer_Init(void);
uint16_t Potentiometer_ReadRaw(void);
unsigned int Potentiometer_ToPercent(uint16_t reading);

#endif
