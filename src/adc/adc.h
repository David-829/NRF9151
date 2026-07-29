#ifndef ADC_H
#define ADC_H
#include <nrfx_saadc.h>

#define SAADC_PA8_PIN NRF_SAADC_INPUT_AIN4
#define SAADC_PA5_PIN NRF_SAADC_INPUT_AIN5
#define SAADC_PA4_PIN NRF_SAADC_INPUT_AIN6

void configure_saadc(void);
uint16_t ADC_data(uint32_t channel);
#endif

