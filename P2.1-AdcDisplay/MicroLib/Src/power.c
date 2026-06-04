#include <stdbool.h>
#include <stdint.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/prcm.h"
#include "microlib/inc/uart.h"
const uint32_t PeripheralPrcmMapping[][2] = {
                                             PRCM_CAMERA, CAMERA_BASE,
                                             PRCM_I2S,    I2S_BASE,
                                             PRCM_SDHOST, SDHOST_BASE,
                                             PRCM_GSPI,  GSPI_BASE,
                                             PRCM_LSPI,  LSPI_BASE,
                                             PRCM_UDMA,  UDMA_BASE,
                                             PRCM_GPIOA0, GPIOA0_BASE,
                                             PRCM_GPIOA1, GPIOA1_BASE,
                                             PRCM_GPIOA2, GPIOA2_BASE,
                                             PRCM_GPIOA3, GPIOA3_BASE,
                                             PRCM_GPIOA4, GPIOA4_BASE,
                                             PRCM_WDT,    WDT_BASE,
                                             PRCM_UARTA0, UARTA0_BASE,
                                             PRCM_UARTA1, UARTA1_BASE,
                                             PRCM_TIMERA0,  TIMERA0_BASE,
                                             PRCM_TIMERA1,  TIMERA1_BASE,
                                             PRCM_TIMERA2,  TIMERA2_BASE,
                                             PRCM_TIMERA3,  TIMERA3_BASE,
                                             PRCM_DTHE,     DTHE_BASE,
                                             PRCM_SSPI,     SSPI_BASE,
                                             PRCM_I2CA0,    I2CA0_BASE,
                                             0, 0,
};

static uint8_t Power_FindPrcmBase( uint32_t *PrcmBase, uint32_t PeripheralBase ) {
    uint8_t i = 0;
    uint8_t Ret = 0;

    while( PeripheralPrcmMapping[i][1] != 0 ) {
        if( PeripheralPrcmMapping[i][1] == PeripheralBase ) {
            *PrcmBase = PeripheralPrcmMapping[i][0];
            Ret = 1;
            break;
        }
        i++;
    }
    return Ret;
}

void Power_ClockEnable( uint32_t PeripheralBase ) {
    uint32_t PrcmBase = 0;
    if( !Power_FindPrcmBase(&PrcmBase,PeripheralBase) ) {
        PRINTF("Waring: Power_ClockEnable: No PRCM base for peripheral base %x found!\n", PeripheralBase );
    } else {
        PRCMPeripheralClkEnable(PrcmBase, PRCM_RUN_MODE_CLK | PRCM_SLP_MODE_CLK);
        while(!PRCMPeripheralStatusGet(PrcmBase));
    }
}

void Power_ClockDisable( uint32_t PeripheralBase ) {
    uint32_t PrcmBase = 0;
    if( !Power_FindPrcmBase(&PrcmBase,PeripheralBase) ) {
        PRINTF("Waring: Power_ClockDisable: No PRCM base for peripheral base %x found!\n", PeripheralBase );
    } else {
        PRCMPeripheralClkDisable(PrcmBase, PRCM_RUN_MODE_CLK | PRCM_SLP_MODE_CLK);
    }
}


uint32_t Power_ClockGet( uint32_t PeripheralBase ) {
    uint32_t PrcmBase = 0;
    if( !Power_FindPrcmBase(&PrcmBase,PeripheralBase) ) {
        PRINTF("Waring: Power_ClockGet: No PRCM base for peripheral base %x found!\n", PeripheralBase );
    } else {
        return PRCMPeripheralClockGet(PrcmBase);
    }
    return 0;
}

void Power_Reset( uint32_t PeripheralBase ) {
    uint32_t PrcmBase = 0;
    if( !Power_FindPrcmBase(&PrcmBase,PeripheralBase) ) {
        PRINTF("Waring: Power_Reset: No PRCM base for peripheral base %x found!\n", PeripheralBase );
    } else {
        PRCMPeripheralReset(PrcmBase);
    }
}
