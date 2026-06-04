#ifndef _ADC_H_
#define _ADC_H_

typedef enum {
    ADC_CH0,
    ADC_CH1,
    ADC_CH2,
    ADC_CH3,
} ADC_CHANNEL_TypeDef;

void Adc_Init( void );
uint16_t Adc_GetResult( uint8_t Channel );


#endif
