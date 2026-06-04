#include <stdbool.h>
#include <stdint.h>
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/adc.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/adc.h"


void Adc_Init( void ) {
    ADCEnable(ADC_BASE);
    ADCChannelEnable(ADC_BASE, ADC_CH_1 );
}

uint16_t Adc_GetResult( uint8_t Channel ) {
    uint32_t CW;
    uint32_t ChannelMap = Channel*8;
    while (ADCFIFOLvlGet(ADC_BASE, ChannelMap) == 0);
    CW = ADCFIFORead(ADC_BASE, ChannelMap);
    return ((CW >> 2) & 0x0FFF);
}

