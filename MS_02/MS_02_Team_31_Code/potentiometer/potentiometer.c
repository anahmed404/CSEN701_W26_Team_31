#include "potentiometer.h"
#include "hardware/adc.h"

enum { POTENTIOMETER_ADC_CHANNEL = 0 };

void Potentiometer_Init(void)
{
    adc_init();
    adc_gpio_init(POTENTIOMETER_PIN);
}

uint16_t Potentiometer_ReadRaw(void)
{
    adc_select_input(POTENTIOMETER_ADC_CHANNEL);
    return adc_read();
}

unsigned int Potentiometer_ToPercent(uint16_t reading)
{
    return (reading * 100u + POTENTIOMETER_ADC_MAX / 2) / POTENTIOMETER_ADC_MAX;
}
