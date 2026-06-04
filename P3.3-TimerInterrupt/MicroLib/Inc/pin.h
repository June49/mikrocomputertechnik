#ifndef _PIN_H_
#define _PIN_H_



typedef enum {
    PIN_GPIO_IN,
    PIN_GPIO_IN_PULLUP,
    PIN_GPIO_IN_PULLDOWN,
    PIN_GPIO_OUT,
    PIN_ANALOG_IN,
    PIN_TIMER_OUT,
    PIN_TIMER_IN,
} PIN_MODE_TypeDef;

uint8_t MapGpioToPin( uint8_t GpioNum );

void Pin_Init( uint16_t GpioPin, uint8_t Mode );
void Pin_SetOutputHigh( uint16_t GpioPin );
void Pin_SetOutputLow( uint16_t GpioPin );
void Pin_SetOutput( uint16_t GpioPin, uint8_t State );
void Pin_ToggleOutput( uint16_t GpioPin );
uint8_t Pin_GetInput( uint16_t GpioPin );
#endif
