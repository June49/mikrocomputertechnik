#include <stdbool.h>
#include <stdint.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/inc/hw_nvic.h"
#include "driverlib/inc/hw_ocp_shared.h"
#include "driverlib/pin.h"
#include "driverlib/prcm.h"
#include "driverlib/udma.h"
#include "driverlib/interrupt.h"
#include "driverlib/systick.h"
#include "microlib/inc/system.h"
#include "microlib/inc/rtc.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/reg.h"
#include "microlib/inc/power.h"


/*
 *  ======== Board_debugHeader ========
 *  This structure prevents the CC32XXSF bootloader from overwriting the
 *  internal FLASH; this allows us to flash a program that will not be
 *  overwritten by the bootloader with the encrypted program saved in
 *  "secure/serial flash".
 *
 *  This structure must be placed at the beginning of internal FLASH (so
 *  the bootloader is able to recognize that it should not overwrite
 *  internal FLASH).
 */

#define __SF_DEBUG__

#if defined (__SF_DEBUG__) || defined(__SF_NODEBUG__)
#if defined(__TI_COMPILER_VERSION__)
#pragma DATA_SECTION(Board_debugHeader, ".dbghdr")
#pragma RETAIN(Board_debugHeader)
#elif defined(__IAR_SYSTEMS_ICC__)
#pragma location=".dbghdr"
#elif defined(__GNUC__)
__attribute__ ((section (".dbghdr")))
#endif
#if defined(__SF_DEBUG__)
const uint32_t Board_debugHeader[] = {
                                      0x5AA5A55A,
                                      0x000FF800,
                                      0xEFA3247D
};
/*
const uint32_t Board_debugHeader[] = {
                                      0xFFFFFFFF,
                                      0xFFFFFFFF,
                                      0xFFFFFFFF
};
*/
#elif defined (__SF_NODEBUG__)
const uint32_t Board_debugHeader[] = {
                                      0xFFFFFFFF,
                                      0xFFFFFFFF,
                                      0xFFFFFFFF
};
#endif
#endif



#if defined(__TI_COMPILER_VERSION__)
#pragma DATA_ALIGN(dmaControlTable, 1024)
#elif defined(__IAR_SYSTEMS_ICC__)
#pragma data_alignment=1024
#elif defined(__GNUC__)
__attribute__ ((aligned (1024)))
#endif
static tDMAControlTable dmaControlTable[64];

/*
static void Dma_ErrorIsr(uintptr_t arg)
{
    int status = uDMAErrorStatusGet();
    uDMAErrorStatusClear();

    // Suppress unused variable warning
    (void)status;

    PRINTF("DMA Error!\n");

    while (1);
}
*/

void Dma_Init( void ) {
    PRCMPeripheralClkEnable(PRCM_UDMA, PRCM_RUN_MODE_CLK | PRCM_SLP_MODE_CLK);
    while(!PRCMPeripheralStatusGet(PRCM_UDMA));

    /*
    IntRegister(INT_UDMAERR,(void(*)(void))Dma_ErrorIsr);
    IntPrioritySet(INT_UDMAERR, INT_PRIORITY_LVL_0);
    IntEnable(INT_UDMAERR);
    */

    PRCMPeripheralReset(PRCM_UDMA);
    uDMAEnable();
    uDMAControlBaseSet(dmaControlTable);
}


volatile uint32_t SysTickCount = 0;
void SysTickHandler(void)
{
    SysTickCount ++;
}
static void SysTick_Init(void)
{
    SysTickPeriodSet(CPU_CLOCK_HZ / 1000);
    HWREG(NVIC_ST_CURRENT) = 0;
    SysTickEnable();
    SysTickIntEnable();
}

uint32_t GetTick( void ) {
    return SysTickCount;
}

/*
void Delay( uint32_t TimeMs ) {
    uint32_t TimeStart = GetTick();
    while( GetTick() - TimeStart < TimeMs );
}
*/



void System_Init( void ) {
    PRCMCC3200MCUInit();
    // SPI_FLASH_CLK: Pin 11:
    PinModeSet(PIN_11, PIN_MODE_1);
    PinConfigSet(PIN_11, 0x80, PIN_TYPE_STD_PD); // Strength: 8 mA

    // SPI_FLASH_DOUT: Pin 12
    PinModeSet(PIN_12, PIN_MODE_1);
    PinConfigSet(PIN_12, 0x80, PIN_TYPE_STD_PD); // Strength: 8 mA

    HWREG( OCP_SHARED_BASE + OCP_SHARED_O_MEM_TOPMUXCTRL_IFORCE) |= 0x11; // Enable ANTSEL1,2

    SysTick_Init();
    Dma_Init();

    Rtc_SetSeconds(0); // Reset RTC (requires get time via SNTP)

    //PinHysteresisSet(PIN_HYSTERESIS_OFF);
    PinHysteresisSet(PIN_HYSTERESIS_10);

    // Enable all GPIOs and reset them to gpio input
    Power_ClockEnable(GPIOA0_BASE);
    Power_ClockEnable(GPIOA1_BASE);
    Power_ClockEnable(GPIOA2_BASE);
    Power_ClockEnable(GPIOA3_BASE);
    Power_ClockEnable(GPIOA4_BASE);

    GPIO_DIR_A0 = 0;
    GPIO_DIR_A1 = 0;
    GPIO_DIR_A2 = 0;
    GPIO_DIR_A3 = 0;
    GPIO_DIR_A4 = 0;

    // reset buttons and LEDs to pin mode 1 (requires set to pin mode 0: GPIO)

    PIN_CONFIG_10 = 2; // DR    Mode 1: I2C. But I2C is used by different pin!
    PIN_CONFIG_11 = 2; // DG    Mode 1: I2C. But I2C is used by different pin!
    PIN_CONFIG_9  = 1; // DB

    PIN_CONFIG_26 = 1; // D1
    PIN_CONFIG_27 = 1; // D2
    PIN_CONFIG_16 = 1; // D3
    PIN_CONFIG_30 = 1; // D4

    PIN_CONFIG_6 = 1;  // B1
    PIN_CONFIG_7 = 1;  // B2
    PIN_CONFIG_17 = 1; // B3

}

void Isr_Register( uint32_t IrqNum, void (*Isr)(void) ) {
    IntRegister(IrqNum,Isr);
    IntEnable(IrqNum);
}

void Isr_EnableAll( void ) {
    IntMasterEnable();
}

void Isr_EnableAllNested( uint8_t EnablePrev ) {
    if( EnablePrev ) {
        IntMasterEnable();
    }
}

uint8_t Isr_DisableAll( void ) {
    return IntMasterDisable();
}
