#include <stdint.h>
#include <stddef.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_ints.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/prcm.h"
#include "driverlib/gpio.h"
#include "driverlib/pin.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/power.h"

static const uint32_t GpioBaseAddresses[] = {
                                             GPIOA0_BASE, GPIOA1_BASE,
                                             GPIOA2_BASE, GPIOA3_BASE,
                                             GPIOA4_BASE
};

#define PIN_XX  0xFF
// Table GPIO to Pin, e.g., GPIO 00 is Pin 50
static const uint8_t PinTable[] = {
                                   // 00     01      02      03      04      05      06      07
                                   PIN_50, PIN_55, PIN_57, PIN_58, PIN_59, PIN_60, PIN_61, PIN_62,
                                   // 08     09      10      11      12      13      14      15
                                   PIN_63, PIN_64, PIN_01, PIN_02, PIN_03, PIN_04, PIN_05, PIN_06,
                                   // 16     17      18      19      20      21      22      23
                                   PIN_07, PIN_08, PIN_XX, PIN_XX, PIN_XX, PIN_XX, PIN_15, PIN_16,
                                   // 24     25      26      27      28      29      30      31
                                   PIN_17, PIN_21, PIN_29, PIN_30, PIN_18, PIN_20, PIN_53, PIN_45,
                                   // 32
                                   PIN_52
};


uint8_t MapGpioToPin( uint8_t GpioNum ) {
    return PinTable[GpioNum];
}

void Pin_Init( uint16_t GpioNum, uint8_t Mode ) {

    uint32_t PortBase;
    uint32_t Pin;
    uint8_t PinMap;

    // Gpio: 8 pins per port
    PortBase = GpioBaseAddresses[GpioNum/8];
    PinMap = 1<<(GpioNum&7);

    Pin = PinTable[GpioNum];

    if( Mode != PIN_ANALOG_IN ) {
        Power_ClockEnable(PortBase);
    }

    if( Mode == PIN_GPIO_OUT ) {
        PinModeSet(Pin, PIN_MODE_0);
        GPIODirModeSet(PortBase, PinMap, GPIO_DIR_MODE_OUT );
        PinConfigSet(Pin, PIN_STRENGTH_2MA, PIN_TYPE_STD );
        GPIOPinWrite(PortBase, PinMap, 0 );
    } else if( Mode == PIN_GPIO_IN || Mode == PIN_GPIO_IN_PULLUP || Mode == PIN_GPIO_IN_PULLDOWN ) {
        PinModeSet(Pin, PIN_MODE_0);
        GPIODirModeSet(PortBase, PinMap, GPIO_DIR_MODE_IN );
        uint32_t Type = PIN_TYPE_STD;
        if( Mode == PIN_GPIO_IN_PULLUP ) {
            Type = PIN_TYPE_STD_PU;
        } else if( Mode == PIN_GPIO_IN_PULLDOWN ) {
            Type = PIN_TYPE_STD_PD;
        }
        PinConfigSet(Pin, PIN_STRENGTH_2MA, Type );
    } else if( Mode == PIN_ANALOG_IN ) {
        // Warning: Only GPIO 03 (Pin 58) is allowed for ADC in.
        // All other pins are not allowed for ADC in, because ADC only tolerates 1.8V input max!
        if( GpioNum == 3 ) {
            PinTypeADC(Pin, PIN_MODE_255);
        }
    } else if( Mode == PIN_TIMER_OUT ) {
        uint8_t PinMode = 255;
        switch( GpioNum ) {
        case 9:
        case 10:
        case 11:
            PinMode = 3; break;
        case 24: PinMode = 5; break;
        case 25: PinMode = 9; break;
        default:
            break;
        }
        if( PinMode != 0xff ) {
            PinTypeTimer(Pin, PinMode);
        }
    } else if( Mode == PIN_TIMER_IN ) {
        uint8_t PinMode = 255;
        switch( GpioNum ) {
        case 0:
        case 1:
        case 2:
        case 5:
        case 6:
            PinMode = 7; break;
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            PinMode = 12; break;
        case 24:
        case 30:
            PinMode = 4; break;
        case 15:
        case 16:
            PinMode = 13; break;
        case 22:
            PinMode = 5; break;
        }
        if( PinMode != 0xff ) {
            PinModeSet(Pin, PinMode);
        }
    }
}

void Pin_SetOutputHigh( uint16_t GpioNum ) {
    uint32_t PortBase = GpioBaseAddresses[GpioNum/8];
    uint8_t PinMap = 1<<(GpioNum&7);
    GPIOPinWrite(PortBase, PinMap, 0xff);
}

void Pin_SetOutputLow( uint16_t GpioNum ) {
    uint32_t PortBase = GpioBaseAddresses[GpioNum/8];
    uint8_t PinMap = 1<<(GpioNum&7);
    GPIOPinWrite(PortBase, PinMap, 0);
}

void Pin_SetOutput( uint16_t GpioNum, uint8_t State ) {
    uint32_t PortBase = GpioBaseAddresses[GpioNum/8];
    uint8_t PinMap = 1<<(GpioNum&7);
    uint8_t Value = 0;
    if( State != 0 ) {
        Value = 0xff;
    }
    GPIOPinWrite(PortBase, PinMap, Value);
}

void Pin_ToggleOutput( uint16_t GpioNum ) {
    uint32_t PortBase = GpioBaseAddresses[GpioNum/8];
    uint8_t PinMap = 1<<(GpioNum&7);
    uint32_t value = GPIOPinRead(PortBase, PinMap);
    value ^= (uint32_t)PinMap;
    GPIOPinWrite(PortBase, PinMap, value);
}

uint8_t Pin_GetInput( uint16_t GpioNum ) {
    uint32_t PortBase = GpioBaseAddresses[GpioNum/8];
    uint8_t PinMap = 1<<(GpioNum&7);
    if( GPIOPinRead(PortBase, PinMap) ) {
        return 1;
    } else {
        return 0;
    }
}

