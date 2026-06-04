#include <stdbool.h>
#include <stdint.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/inc/hw_apps_config.h"
#include "driverlib/inc/hw_timer.h"
#include "driverlib/inc/hw_ints.h"
#include "driverlib/interrupt.h"
#include "driverlib/prcm.h"
#include "driverlib/timer.h"
#include "driverlib/pin.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/power.h"
#include "microlib/inc/system.h"
#include "microlib/inc/timer.h"


/*
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_ints.h"

#define TIMER_PIN_CONFIG_T0A  ((0 << 28) | (0 << 24) | (INT_TIMERA0A << 16))
#define TIMER_PIN_CONFIG_T0B  ((0 << 28) | (1 << 24) | (INT_TIMERA0B << 16))
#define TIMER_PIN_CONFIG_T1A  ((1 << 28) | (0 << 24) | (INT_TIMERA1A << 16))
#define TIMER_PIN_CONFIG_T1B  ((1 << 28) | (1 << 24) | (INT_TIMERA1B << 16))
#define TIMER_PIN_CONFIG_T2A  ((2 << 28) | (0 << 24) | (INT_TIMERA2A << 16))
#define TIMER_PIN_CONFIG_T2B  ((2 << 28) | (1 << 24) | (INT_TIMERA2B << 16))
#define TIMER_PIN_CONFIG_T3A  ((3 << 28) | (0 << 24) | (INT_TIMERA3A << 16))
#define TIMER_PIN_CONFIG_T3B  ((3 << 28) | (1 << 24) | (INT_TIMERA3B << 16))

#define TIMER_PIN_CONFIG_GPIO(x)   ((x/8)<<12 | (x<<4))
#define TIMER_PIN_CONFIG_GPIO_NONE (0xfff<<4)


#define PIN_CONFIG_TIMER(Config)       (((Config) >> 28) & 0xF)
#define PIN_CONFIG_TIMER_HALF(Config)  (((Config) >> 24) & 0xF)
#define PIN_CONFIG_TIMER_INT(Config)   (((Config) >> 16) & 0xFF)
#define PIN_CONFIG_GPIO_PORT(Config)   (((Config) >> 12) & 0xF)
#define PIN_CONFIG_GPIO_PIN(Config)    (((Config) >> 4) & 0xFF)
#define PIN_CONFIG_PIN_MODE(Config)       (((Config) >> 0) & 0xF)

#define PWM_PIN_01  (TIMER_PIN_CONFIG_T3A | TIMER_PIN_CONFIG_GPIO(10)   | 0x3)
#define PWM_PIN_02  (TIMER_PIN_CONFIG_T3B | TIMER_PIN_CONFIG_GPIO(11)   | 0x3)
#define PWM_PIN_17  (TIMER_PIN_CONFIG_T0A | TIMER_PIN_CONFIG_GPIO(24)   | 0x5)
#define PWM_PIN_19  (TIMER_PIN_CONFIG_T1B | TIMER_PIN_CONFIG_GPIO_NONE  | 0x8)
#define PWM_PIN_21  (TIMER_PIN_CONFIG_T1A | TIMER_PIN_CONFIG_GPIO(25)   | 0x9)
#define PWM_PIN_64  (TIMER_PIN_CONFIG_T2B | TIMER_PIN_CONFIG_GPIO(9)    | 0x3)

#define CAPTURE_PIN_01  (TIMER_PIN_CONFIG_T0B | TIMER_PIN_CONFIG_GPIO(10) | 0xC)
#define CAPTURE_PIN_02  (TIMER_PIN_CONFIG_T1A | TIMER_PIN_CONFIG_GPIO(11) | 0xC)
#define CAPTURE_PIN_03  (TIMER_PIN_CONFIG_T1B | TIMER_PIN_CONFIG_GPIO(12) | 0xC)
#define CAPTURE_PIN_04  (TIMER_PIN_CONFIG_T2A | TIMER_PIN_CONFIG_GPIO(13) | 0xC)
#define CAPTURE_PIN_05  (TIMER_PIN_CONFIG_T2B | TIMER_PIN_CONFIG_GPIO(14) | 0xC)
#define CAPTURE_PIN_06  (TIMER_PIN_CONFIG_T3A | TIMER_PIN_CONFIG_GPIO(15) | 0xD)
#define CAPTURE_PIN_07  (TIMER_PIN_CONFIG_T3B | TIMER_PIN_CONFIG_GPIO(16) | 0xD)
#define CAPTURE_PIN_15  (TIMER_PIN_CONFIG_T2A | TIMER_PIN_CONFIG_GPIO(22) | 0x5)
#define CAPTURE_PIN_17  (TIMER_PIN_CONFIG_T3A | TIMER_PIN_CONFIG_GPIO(24) | 0x4)
#define CAPTURE_PIN_50  (TIMER_PIN_CONFIG_T0A | TIMER_PIN_CONFIG_GPIO(0)  | 0x7)
#define CAPTURE_PIN_53  (TIMER_PIN_CONFIG_T2B | TIMER_PIN_CONFIG_GPIO(30) | 0x4)
#define CAPTURE_PIN_55  (TIMER_PIN_CONFIG_T0B | TIMER_PIN_CONFIG_GPIO(1)  | 0x7)
#define CAPTURE_PIN_57  (TIMER_PIN_CONFIG_T1A | TIMER_PIN_CONFIG_GPIO(2)  | 0x7)
#define CAPTURE_PIN_60  (TIMER_PIN_CONFIG_T2B | TIMER_PIN_CONFIG_GPIO(5)  | 0x7)
#define CAPTURE_PIN_61  (TIMER_PIN_CONFIG_T3A | TIMER_PIN_CONFIG_GPIO(6)  | 0x7)
#define CAPTURE_PIN_63  (TIMER_PIN_CONFIG_T3A | TIMER_PIN_CONFIG_GPIO(8)  | 0xC)
#define CAPTURE_PIN_64  (TIMER_PIN_CONFIG_T0A | TIMER_PIN_CONFIG_GPIO(9)  | 0xC)
*/

extern void Capture_Isr( void );
extern void Timer_Isr( void );

static const uint32_t TimerBaseAddresses[4] = {
                                               TIMERA0_BASE,
                                               TIMERA1_BASE,
                                               TIMERA2_BASE,
                                               TIMERA3_BASE,
};

static const uint32_t TimerHalves[2] = {
                                        TIMER_A,
                                        TIMER_B,
};

static struct {
    uint32_t MaxValue;
} TimerConfig[8];

void HiResTimer_Init( void ) {
    uint32_t TimerBase = TIMERA0_BASE;
    uint16_t TimerHalf = TIMER_A;
    Power_ClockEnable(TimerBase);
    TimerDisable(TimerBase, TimerHalf);

    // Mode: Period up --> set prescaler to 0xff and read timer value from TAV register --> 24 bit counter

    if (TimerHalf == TIMER_A) {
        HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TAMR_PERIOD | TIMER_TAMR_TACDIR;
        //HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TAMR_PERIOD; // 0x02
        //HWREG(TimerBase + TIMER_O_TAMR) = TIMER_CFG_A_PERIODIC_UP; // 0x32
        //HWREG(TimerBase + TIMER_O_TAMR) = TIMER_CFG_A_CAP_TIME_UP;  // 0x17
        //HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TACMR | TIMER_TAMR_TACDIR | TIMER_TAMR_TAMR_CAP; // 0x04 | 0x10 | 0x03
        //HWREG(TimerBase + TIMER_O_TAMR) = TIMER_CFG_A_PERIODIC_UP;
    } else {
        //HWREG(TimerBase + TIMER_O_TBMR) = TIMER_TBMR_TBMR_PERIOD | TIMER_TBMR_TBCDIR;
        //HWREG(TimerBase + TIMER_O_TBMR) = TIMER_CFG_B_CAP_TIME_UP;
    }

    HWREG(TimerBase + TIMER_O_CFG) = TIMER_CFG_16_BIT;
    TimerValueSet(TimerBase, TimerHalf, 0);
    TimerPrescaleSet(TimerBase, TimerHalf, 0xff);
    TimerEnable(TimerBase, TimerHalf);
}

uint32_t HiResTimer_GetTick( void ) {
    return HWREG(TIMERA0_BASE + TIMER_O_TAV);
    //return HWREG(TIMERA0_BASE + TIMER_O_TAR);
}

uint32_t HiResTimer_GetTimeUs( uint32_t TickStart, uint32_t TickEnd ) {
    uint32_t TickDiff;
    if (TickEnd < TickStart) {
        TickDiff = TickEnd + (0xFFFFFF - TickStart);
    } else {
        TickDiff = TickEnd - TickStart;
    }
    return TickDiff/CPU_CLOCK_MHZ;
}

void Timer_Init( TIMER_TypeDef Timer, uint32_t MaxValue ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    Power_ClockEnable(TimerBase);
    TimerDisable(TimerBase, TimerHalf);
    // Set TnILD to load new period value AFTER overflow!
    // Works only in counting down mode (default mode)
    // Counting up mode activated by TnCDIR bit (not used here).
    if (TimerHalf == TIMER_A) {
        HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TAMR_PERIOD | TIMER_TAMR_TAILD;
    } else {
        HWREG(TimerBase + TIMER_O_TBMR) = TIMER_TBMR_TBMR_PERIOD | TIMER_TBMR_TBILD;
    }
    //HWREG(TimerBase + TIMER_O_CFG) = TIMER_CFG_16_BIT;
    HWREG(TimerBase + TIMER_O_CFG) = TIMER_CFG_32_BIT_TIMER;
    HWREG(TimerBase + TIMER_O_IMR) &= ~TimerHalf; // Disable all interrupts
    HWREG(TimerBase + TIMER_O_ICR) = ~TimerHalf; // Clear all interrupts
    //TimerPrescaleSet(TimerBase, TimerHalf, CompareValue>>16);
    //TimerLoadSet(TimerBase, TimerHalf, CompareValue&0xffff);
    TimerLoadSet(TimerBase, TimerHalf, MaxValue);
    //TimerEnable(TimerBase, TimerHalf);
}

void Timer_Start( TIMER_TypeDef Timer ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    TimerEnable(TimerBase, TimerHalf);
}

void Timer_Stopp( TIMER_TypeDef Timer ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    TimerDisable(TimerBase, TimerHalf);
}

void Timer_InitPwm( TIMER_TypeDef Timer, uint32_t MaxValue ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    Power_ClockEnable(TimerBase);
    TimerDisable(TimerBase, TimerHalf );
    HWREG(TimerBase + TIMER_O_CFG) = TIMER_CFG_16_BIT;
    if (TimerHalf == TIMER_A) {
        HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TAAMS | TIMER_TAMR_TAMR_PERIOD;
    } else {
        HWREG(TimerBase + TIMER_O_TBMR) = TIMER_TBMR_TBAMS | TIMER_TBMR_TBMR_PERIOD;
    }
    TimerControlLevel(TimerBase, TimerHalf, true);
    TimerPrescaleSet(TimerBase, TimerHalf, MaxValue>>16 );
    TimerLoadSet(TimerBase, TimerHalf, MaxValue&0xffff );

    TimerConfig[Timer].MaxValue = MaxValue-1; // Already subtract 1 for easy checking afterwards!

    //TimerPrescaleSet(TimerBase, TimerHalf, MaxValue/0xffff );
    //TimerLoadSet(TimerBase, TimerHalf, MaxValue%0xffff );

    TimerPrescaleMatchSet(TimerBase, TimerHalf, 0 );
    TimerMatchSet(TimerBase, TimerHalf, 0 );
    TimerEnable(TimerBase, TimerHalf );
}

void Timer_InitCapture( TIMER_TypeDef Timer ) {
    // Enable external trigger on all capture pins CT_CCP[7-0]
    HWREG(APPS_CONFIG_BASE + APPS_CONFIG_O_GPT_TRIG_SEL) = 0xFF;
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];

    Power_ClockEnable(TimerBase);
    TimerDisable(TimerBase, TimerHalf);
    TimerControlEvent(TimerBase, TimerHalf, TIMER_EVENT_POS_EDGE);

    HWREG(TimerBase + TIMER_O_CFG) = TIMER_CFG_16_BIT;
    // Counting up:
    if (TimerHalf == TIMER_A) {
        HWREG(TimerBase + TIMER_O_TAMR) = TIMER_TAMR_TACMR | TIMER_TAMR_TAMR_CAP | TIMER_TAMR_TACDIR;
    } else {
        HWREG(TimerBase + TIMER_O_TBMR) = TIMER_TBMR_TBCMR | TIMER_TBMR_TBMR_CAP | TIMER_TBMR_TBCDIR;
    }

    HWREG(TimerBase + TIMER_O_IMR) &= ~TimerHalf; // Disable all interrupts
    HWREG(TimerBase + TIMER_O_ICR) = ~TimerHalf; // Clear all interrupts

    // Upper value:
    TimerPrescaleSet(TimerBase, TimerHalf, 0xff );
    TimerLoadSet(TimerBase, TimerHalf, 0xffff);

    TimerValueSet(TimerBase, TimerHalf, 0);
    TimerEnable(TimerBase, TimerHalf);
}

void Timer_SetMaxValue( TIMER_TypeDef Timer, uint32_t MaxValue ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    TimerLoadSet(TimerBase, TimerHalf, MaxValue);
}

void Timer_SetPwmValue( TIMER_TypeDef Timer, uint32_t PwmValue ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    if( PwmValue > TimerConfig[Timer].MaxValue ) {
        PwmValue = TimerConfig[Timer].MaxValue;
    }

    TimerPrescaleMatchSet(TimerBase, TimerHalf, PwmValue>>16 );
    TimerMatchSet(TimerBase, TimerHalf, PwmValue&0xffff );
    //TimerPrescaleMatchSet(TimerBase, TimerHalf, PwmValue/0xffff );
    //TimerMatchSet(TimerBase, TimerHalf, PwmValue%0xffff );
}

uint32_t Timer_GetCaptureValue( TIMER_TypeDef Timer ) {
    uint32_t TimerBase = TimerBaseAddresses[Timer/2];
    uint16_t TimerHalf = TimerHalves[Timer&1];
    return TimerValueGet(TimerBase, TimerHalf);
}

void Timer_EnableOverflowIrq( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_TIMA_TIMEOUT;
    if( Timer&1 ) {
        Flag = TIMER_TIMB_TIMEOUT;
    }
    TimerIntEnable( Base, Flag );
}

void Timer_EnableCaptureIrq( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_CAPA_EVENT;
    if( Timer&1 ) {
        Flag = TIMER_CAPB_EVENT;
    }
    TimerIntEnable( Base, Flag );
}

void Timer_ClearOverflowFlag( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_TIMA_TIMEOUT;
    if( Timer&1 ) {
        Flag = TIMER_TIMB_TIMEOUT;
    }
    TimerIntClear( Base, Flag );
}

void Timer_ClearCaptureFlag( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_CAPA_EVENT;
    if( Timer&1 ) {
        Flag = TIMER_CAPB_EVENT;
    }
    TimerIntClear( Base, Flag );
}

uint8_t Timer_GetOverflowFlag( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_TIMA_TIMEOUT;
    if( Timer&1 ) {
        Flag = TIMER_TIMB_TIMEOUT;
    }
    if( TimerIntStatus(Base,false) & Flag ) {
        return 1;
    }
    return 0;
}

uint8_t Timer_GetCaptureFlag( TIMER_TypeDef Timer ) {
    uint32_t Base = TimerBaseAddresses[Timer/2];
    uint32_t Flag = TIMER_CAPA_EVENT;
    if( Timer&1 ) {
        Flag = TIMER_CAPB_EVENT;
    }
    if( TimerIntStatus(Base,false) & Flag ) {
        return 1;
    }
    return 0;
}









