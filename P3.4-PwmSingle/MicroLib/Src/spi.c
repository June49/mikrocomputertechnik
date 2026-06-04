#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_ints.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/inc/hw_apps_rcm.h"
#include "driverlib/inc/hw_gprcm.h"
#include "driverlib/inc/hw_mcspi.h"
#include "driverlib/prcm.h"
#include "driverlib/gpio.h"
#include "driverlib/pin.h"
#include "driverlib/spi.h"
#include "driverlib/rom.h"
#include "driverlib/interrupt.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/power.h"
#include "microlib/inc/delay.h"
#include "microlib/inc/spi.h"

// Bit 7-4: Pin number
// Bit 3-0: Pin mode
#define SPI_PIN_05_CLK      (4<<4) | 0x7
#define SPI_PIN_06_MISO     (5<<4) | 0x7
#define SPI_PIN_07_MOSI     (6<<4) | 0x7
#define SPI_PIN_08_CS       (7<<4) | 0x7
#define SPI_PIN_45_CLK     (44<<4) | 0x7
#define SPI_PIN_50_CS      (49<<4) | 0x9
#define SPI_PIN_52_MOSI    (51<<4) | 0x8
#define SPI_PIN_53_MISO    (52<<4) | 0x7
#define SPI_PIN_NO_CONFIG  0xFFFF

//#define SPI_USE_DMA
//#define SPI_USE_INTERRUPT

#ifdef SPI_USE_DMA
#include "driverlib/inc/hw_mcspi.h"
#include "driverlib/inc/hw_udma.h"
#include "driverlib/udma.h"
#define MAX_DMA_TRANSFER_AMOUNT (1024)
#endif

typedef struct {
    volatile uint32_t ChannelIndexRx;
    volatile uint32_t ChannelIndexTx;
    volatile uint8_t  DataSize;
    uint8_t  FifoTriggerRx;
    uint8_t  FifoTriggerTx;
    volatile uint8_t  TransferComplete;
} SPI_HANDLE_TypeDef;

static SPI_HANDLE_TypeDef SpiHandle_Lspi, SpiHandle_Gspi;

static SPI_HANDLE_TypeDef *Spi_GetHandle( uint32_t Base ) {
    if( Base == LSPI_BASE ) {
        return &SpiHandle_Lspi;
    } else if( Base == GSPI_BASE ) {
        return &SpiHandle_Gspi;
    } else {
        while(1);
    }
}

static uint8_t Spi_GetByteCount( uint8_t BitCount ) {
    if( BitCount < 9 ) {
        return 1;
    } else if( BitCount < 17 ) {
        return 2;
    } else {
        return 4;
    }
}



uint8_t Spi_GetRxFlag( void ) {
    if( HWREG(GSPI_BASE + MCSPI_O_CH0STAT) & MCSPI_CH0STAT_RXS ) {
        return 1;
    } else {
        return 0;
    }
}

uint8_t Spi_GetTxFlag( void ) {
    if( HWREG(GSPI_BASE + MCSPI_O_CH0STAT) & MCSPI_CH0STAT_TXS ) {
        return 1;
    } else {
        return 0;
    }
}

void Spi_WriteData( uint32_t Data ) {
    SPIDataPutNonBlocking(GSPI_BASE, Data);
}

uint32_t Spi_ReadData( void ) {
    uint32_t dummy=0;
    SPIDataGetNonBlocking(GSPI_BASE, (unsigned long *) &dummy);
    return dummy;
}

void Spi_Init( uint32_t BitRate, uint8_t DataSize, uint8_t Pol, uint8_t Pha ) {
    uint32_t Base = GSPI_BASE;
    uint16_t MosiPin = SPI_PIN_52_MOSI;
    uint16_t MisoPin = SPI_PIN_06_MISO;
    uint16_t ClkPin  = SPI_PIN_05_CLK;
    uint32_t CsPolarity = SPI_CS_ACTIVELOW;
    uint32_t CsControl = SPI_SW_CTRL_CS | SPI_3PIN_MODE;

    Power_ClockEnable(Base);

    PinTypeSPI((MosiPin>>4) & 0xff, (MosiPin) & 0xf);
    PinTypeSPI((MisoPin>>4) & 0xff, (MisoPin) & 0xf);
    PinTypeSPI((ClkPin >>4) & 0xff, (ClkPin ) & 0xf);

    SPICSDisable(Base);
    SPIDisable(Base);
    SPIReset(Base);

    SPIConfigSetExpClk(Base, Power_ClockGet(Base), BitRate,
                       SPI_MODE_MASTER, ((Pol&1)<<1)|(Pha&1),
                       (CsControl | SPI_TURBO_OFF | CsPolarity | ((DataSize - 1) << 7)) );

    SPIEnable(Base);
    SPICSEnable(Base);
}


#ifdef SPI_USE_DMA
static void Spi_TransferDmaStart( uint32_t Base, void *DataTx, void *DataRx, uint32_t Size )
{
    void      *PtrTx, *PtrRx;
    uint32_t   ControlOptions;
    uint8_t    dataFrameSizeInBytes;
    uint32_t DummyTx=0, DummyRx;
    uint32_t ControlSize;
    tBoolean IntDisabled;
    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);

    dataFrameSizeInBytes = Spi_GetByteCount(Handle->DataSize);

    if( dataFrameSizeInBytes == 1 ) {
        ControlSize = UDMA_SIZE_8;
    } else if( dataFrameSizeInBytes == 2 ) {
        ControlSize = UDMA_SIZE_16;
    } else if( dataFrameSizeInBytes == 4 ) {
        ControlSize = UDMA_SIZE_32;
    }

    if( DataTx ) {
        ControlOptions = ControlSize | UDMA_DST_INC_NONE | UDMA_ARB_1;
        if( dataFrameSizeInBytes == 1 ) {
            ControlOptions |= UDMA_SRC_INC_8;
        } else if( dataFrameSizeInBytes == 2 ) {
            ControlOptions |= UDMA_SRC_INC_16;
        } else if( dataFrameSizeInBytes == 4 ) {
            ControlOptions |= UDMA_SRC_INC_32;
        }
        PtrTx = DataTx;
    } else {
        ControlOptions = ControlSize | UDMA_DST_INC_NONE | UDMA_SRC_INC_NONE | UDMA_ARB_1;
        PtrTx = &DummyTx;
    }

    uDMAChannelControlSet(Handle->ChannelIndexTx | UDMA_PRI_SELECT, ControlOptions );
    uDMAChannelAttributeDisable(Handle->ChannelIndexTx,  UDMA_ATTR_ALTSELECT);
    uDMAChannelTransferSet(Handle->ChannelIndexTx | UDMA_PRI_SELECT,
                           UDMA_MODE_BASIC, PtrTx, (void *) (Base + MCSPI_O_TX0), Size );

    if( DataRx ) {
        ControlOptions = ControlSize | UDMA_SRC_INC_NONE | UDMA_ARB_1;
        if( dataFrameSizeInBytes == 1 ) {
            ControlOptions |= UDMA_DST_INC_8;
        } else if( dataFrameSizeInBytes == 2 ) {
            ControlOptions |= UDMA_DST_INC_16;
        } else if( dataFrameSizeInBytes == 4 ) {
            ControlOptions |= UDMA_DST_INC_32;
        }
        PtrRx = DataRx;
    } else {
        ControlOptions = ControlSize | UDMA_DST_INC_NONE | UDMA_SRC_INC_NONE | UDMA_ARB_1;
        PtrRx = &DummyRx;
    }

    uDMAChannelControlSet(Handle->ChannelIndexRx | UDMA_PRI_SELECT, ControlOptions );
    uDMAChannelAttributeDisable(Handle->ChannelIndexRx,  UDMA_ATTR_ALTSELECT);
    uDMAChannelTransferSet(Handle->ChannelIndexRx | UDMA_PRI_SELECT,
                           UDMA_MODE_BASIC, (void *) (Base + MCSPI_O_RX0), PtrRx, Size );

    /* A lock is needed because we are accessing shared uDMA memory */
    IntDisabled = IntMasterDisable();

    /*
     * DMA channels 30 and 31 are connected to the SPI peripheral by default.
     * If someone hasn't remapped them to something else already, we remap
     * them to SW.
     */
    if (!(HWREG(UDMA_BASE + UDMA_O_CHMAP3) & UDMA_CHMAP3_CH30SEL_M)) {
        uDMAChannelAssign(UDMA_CH30_SW);
    }
    if (!(HWREG(UDMA_BASE + UDMA_O_CHMAP3) & UDMA_CHMAP3_CH31SEL_M)) {
        uDMAChannelAssign(UDMA_CH31_SW);
    }

    /* Assign the requested DMA channels */
    uDMAChannelAssign(Handle->ChannelIndexRx);
    uDMAChannelAssign(Handle->ChannelIndexTx);

    /* Enable DMA to generate interrupt on SPI peripheral */
    SPIDmaEnable(Base, SPI_RX_DMA | SPI_TX_DMA);
    SPIIntClear(Base, SPI_INT_DMATX);
    SPIIntClear(Base, SPI_INT_DMARX);
#ifdef SPI_USE_INTERRUPT
    SPIIntEnable(Base, SPI_INT_DMARX);
#else
    SPIIntDisable(Base, SPI_INT_DMATX);
    SPIIntDisable(Base, SPI_INT_DMARX);
#endif

    SPIWordCountSet(Base, Size );

    /* Enable channels & start DMA transfers */
    uDMAChannelEnable(Handle->ChannelIndexTx);
    uDMAChannelEnable(Handle->ChannelIndexRx);

    if( !IntDisabled ) {
        IntMasterEnable();
    }

    SPIEnable(Base);
    //SPICSEnable(Base);
}

#endif



#if defined(SPI_USE_DMA) && defined(SPI_USE_INTERRUPT)
static void Spi_Isr( uint32_t Base ) {
    uint32_t intFlags;
    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);

    /*
     * Although the DMATX interrupt is not used by this driver, it seems like
     * it is still triggering DMA interrupts.  The code below will clear &
     * disable the interrupt thus reducing the amount of spurious interrupts.
     */
    intFlags = SPIIntStatus(Base, false);
    if( intFlags & SPI_INT_DMATX ) {
        SPIIntDisable(Base, SPI_INT_DMATX);
        SPIIntClear(Base, SPI_INT_DMATX);
    }

    if( uDMAChannelIsEnabled(Handle->ChannelIndexRx) ) {
        /* DMA has not completed if the channel is still enabled */
        return;
    }

    /* RX DMA channel has completed; disable peripheral */
    SPIDmaDisable(Base, SPI_RX_DMA | SPI_TX_DMA);
    SPIIntDisable(Base, SPI_INT_DMARX);
    SPIIntClear(Base, SPI_INT_DMARX);
    //SPICSDisable(Base);
    SPIDisable(Base);

    Handle->TransferComplete = 1;
}

void Lspi_Isr(void) {
    Spi_Isr(LSPI_BASE);
}

void Gspi_Isr(void) {
    Spi_Isr(GSPI_BASE);
}
#endif

/*
void Gspi_Isr(void) {
    PRINTF("GSPI ISR!\n");
    while(1);
}
 */

static const uint32_t SpiBase[] = {
                                   GSPI_BASE, LSPI_BASE
};

void Spi_InitExt( SPI_INSTANCE_TypeDef SpiInstance, uint32_t BitRate, uint8_t DataSize, uint8_t Pol, uint8_t Pha ) {
    uint32_t Base = SpiBase[SpiInstance];
    //uint32_t PrcmBase;
    uint16_t MosiPin = SPI_PIN_NO_CONFIG;
    uint16_t MisoPin = SPI_PIN_NO_CONFIG;
    uint16_t ClkPin  = SPI_PIN_NO_CONFIG;
    uint16_t CsPin   = SPI_PIN_NO_CONFIG;
    uint32_t CsPolarity;
    uint32_t CsControl;
    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);
#if defined(SPI_USE_DMA) && defined(SPI_USE_INTERRUPT)
    uint32_t IntNum;
    void (*Isr)(void);
#endif

    if( Base == LSPI_BASE ) {
        //PrcmBase = PRCM_LSPI;

        CsPolarity = SPI_CS_ACTIVEHIGH;
        //CsControl = SPI_SW_CTRL_CS;
        CsControl = SPI_HW_CTRL_CS;
#ifdef SPI_USE_DMA
#ifdef SPI_USE_INTERRUPT
        IntNum = INT_LSPI;
        Isr = Lspi_Isr;
#endif
        Handle->ChannelIndexRx = UDMA_CH12_LSPI_RX;
        Handle->ChannelIndexTx = UDMA_CH13_LSPI_TX;
#endif
        Handle->DataSize = DataSize;
        /* Check NWP generation */
        if((HWREG(GPRCM_BASE + GPRCM_O_GPRCM_DIEID_READ_REG4) >> 24) & 0x02) {
            HWREG(ARCM_BASE + APPS_RCM_O_MCSPI_A2_CLK_GEN) = 0x10303;
        } else {
            HWREG(ARCM_BASE + APPS_RCM_O_MCSPI_A2_CLK_GEN) = 0x00;
        }
    } else if( Base == GSPI_BASE ) {
        //PrcmBase = PRCM_GSPI;
        MosiPin    = SPI_PIN_52_MOSI;
        MisoPin    = SPI_PIN_06_MISO;
        ClkPin     = SPI_PIN_05_CLK;
        //CsPin      = SPI_PIN_50_CS;
        CsPolarity = SPI_CS_ACTIVELOW;
        //CsControl  = SPI_HW_CTRL_CS;
        CsControl  = SPI_SW_CTRL_CS | SPI_3PIN_MODE;
#ifdef SPI_USE_DMA
#ifdef SPI_USE_INTERRUPT
        IntNum = INT_GSPI;
        Isr = Gspi_Isr;
#endif
        Handle->ChannelIndexRx = UDMA_CH6_GSPI_RX;
        Handle->ChannelIndexTx = UDMA_CH7_GSPI_TX;
#endif
        Handle->DataSize = DataSize;

    }

    Power_ClockEnable(Base);

    PinTypeSPI((MosiPin>>4) & 0xff, (MosiPin) & 0xf);
    PinTypeSPI((MisoPin>>4) & 0xff, (MisoPin) & 0xf);
    PinTypeSPI((ClkPin >>4) & 0xff, (ClkPin ) & 0xf);

    if( CsPin != SPI_PIN_NO_CONFIG) {
        PinTypeSPI((CsPin>>4) & 0xff, (CsPin) & 0xf);
    }
#if defined(SPI_USE_DMA) && defined(SPI_USE_INTERRUPT)
    IntRegister(IntNum,Isr);
    IntPrioritySet(IntNum, INT_PRIORITY_LVL_0);
    IntEnable(IntNum);
#endif

    /*
    IntRegister(INT_GSPI,Gspi_Isr);
    IntPrioritySet(INT_GSPI, INT_PRIORITY_LVL_0);
     */

    Handle->FifoTriggerRx = Spi_GetByteCount(DataSize);
    Handle->FifoTriggerTx = Handle->FifoTriggerRx;

    SPICSDisable(Base);
    SPIDisable(Base);
    SPIReset(Base);

    SPIConfigSetExpClk(Base, Power_ClockGet(Base), BitRate,
                       SPI_MODE_MASTER, ((Pol&1)<<1)|(Pha&1),
                       (CsControl | SPI_TURBO_OFF | CsPolarity | ((DataSize - 1) << 7)) );

    SPIFIFOEnable(Base, SPI_RX_FIFO | SPI_TX_FIFO);
    SPIFIFOLevelSet(Base, Handle->FifoTriggerTx, Handle->FifoTriggerRx);
}

void Spi_CloseExt( SPI_INSTANCE_TypeDef SpiInstance ) {
    uint32_t Base = SpiBase[SpiInstance];
#if defined(SPI_USE_DMA) && defined(SPI_USE_INTERRUPT)
    uint32_t IntNum;
    if( Base == LSPI_BASE ) {
        IntNum = INT_LSPI;
    } else if( Base == GSPI_BASE ) {
        IntNum = INT_GSPI;
    }
#endif
    SPICSDisable(Base);
    SPIDisable(Base);
    SPIFIFODisable(Base, SPI_RX_FIFO | SPI_TX_FIFO);
#if defined(SPI_USE_DMA) && defined(SPI_USE_INTERRUPT)
    IntDisable(IntNum);
    IntUnregister(IntNum);
#endif

    Power_ClockDisable(Base);
}

static void Spi_TransferPollingExt( uint32_t Base, void *DataTx, void *DataRx, uint32_t Size )
{
    uint8_t   Increment;
    uint32_t  SizeRemaining;
    void      *PtrRx, *PtrTx;
    uint32_t  BufRx;
    uint32_t  DummyRx, DummyTx=0;

    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);

    //PRINTF("  Transfer Polling\n");

    if( DataRx ) {
        PtrRx = DataRx;
    } else {
        PtrRx = &DummyRx;
    }

    if( DataTx ) {
        PtrTx = DataTx;
    } else {
        PtrTx = &DummyTx;
    }

    Increment = Spi_GetByteCount(Handle->DataSize);
    SizeRemaining = Size;

    /*
     * Start the polling transfer - we MUST set word count to 0; not doing so
     * will raise spurious RX interrupts flags (though interrupts are not enabled).
     */
    SPIWordCountSet(Base, 0);
    SPIEnable(Base);
    SPICSEnable(Base);

    while( SizeRemaining -- ) {
        if (Handle->DataSize < 9) {
            SPIDataPut(Base, *((uint8_t *) PtrTx));
            SPIDataGet(Base, (unsigned long *)&BufRx);
            *((uint8_t *) PtrRx) = (uint8_t) BufRx;
        } else if (Handle->DataSize < 17) {
            SPIDataPut(Base, *((uint16_t *) PtrTx));
            SPIDataGet(Base, (unsigned long *) &BufRx);
            *((uint16_t *) PtrRx) = (uint16_t) BufRx;
        } else {
            SPIDataPut(Base, *((uint32_t *) PtrTx));
            SPIDataGet(Base, (unsigned long * ) PtrRx);
        }

        if( DataRx ) {
            PtrRx = (void *) (((uint32_t) PtrRx) + Increment);
        }
        if( DataTx ) {
            PtrTx = (void *) (((uint32_t) PtrTx) + Increment);
        }
    }

    SPICSDisable(Base);
    SPIDisable(Base);
}

#ifdef SPI_USE_DMA
static void Spi_TransferDmaExt( uint32_t Base, void *DataTx, void *DataRx, uint32_t Size )
{
    void     *PtrRx, *PtrTx;
    uint8_t  Increment;
    uint32_t SizeChunk;
    uint32_t SizeRemaining;
#ifndef SPI_USE_INTERRUPT
    tBoolean IntDisabled;
#endif
    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);



    Increment = Spi_GetByteCount(Handle->DataSize);
    SizeRemaining = Size;

    PtrRx = DataRx;
    PtrTx = DataTx;

    while( 1 ) {
        Handle->TransferComplete = 0;
        SizeChunk = SizeRemaining;
        if( SizeChunk > MAX_DMA_TRANSFER_AMOUNT ) {
            SizeChunk = MAX_DMA_TRANSFER_AMOUNT;
        }
        //PRINTF("  Transfer DMA: %d\n", SizeChunk );

        //IntDisabled = IntMasterDisable();
        Spi_TransferDmaStart(Base,PtrTx,PtrRx,SizeChunk);
        /*
        if( !IntDisabled ) {
            IntMasterEnable();
        }
         */
#ifdef SPI_USE_INTERRUPT
        while( Handle->TransferComplete==0);
#else

#ifdef undef
        IntDisabled = IntMasterDisable();
        /*
        volatile uint32_t ChannelRx = Handle->ChannelIndexRx;
        volatile uint32_t ChannelTx = Handle->ChannelIndexTx;
        volatile uint32_t Base_ = Base;
         */

        while(1) {
            //IntDisabled = IntMasterDisable();
            /*
            if( uDMAChannelIsEnabled(Handle->ChannelIndexRx) ) {
                continue;
            }
            if( uDMAChannelIsEnabled(Handle->ChannelIndexTx) ) {
                continue;
            }
             */

            if( !uDMAChannelIsEnabled(Handle->ChannelIndexRx) &&
                    !uDMAChannelIsEnabled(Handle->ChannelIndexTx) &&
                    (SPIIntStatus(Base, false) & SPI_INT_DMARX) ) {
                if( !IntDisabled ) {
                    IntMasterEnable();
                }
                break;
            }
            if( !IntDisabled ) {
                IntMasterEnable();
            }

            /*
            if( !uDMAChannelIsEnabled(ChannelRx) &&
                    !uDMAChannelIsEnabled(ChannelTx) &&
                    (SPIIntStatus(Base_, false) & SPI_INT_DMARX) ) {

                break;
            }
             */

        }


        if( !IntDisabled ) {
            IntMasterEnable();
        }
#endif
        //IntDisabled = IntMasterDisable();
        volatile tBoolean RxEn = false;
        //MAP_IntMasterEnable();
        while(1) {
            //__disable_interrupt();
            //IntDisabled = IntMasterDisable();
            //IntDisabled = ROM_IntMasterDisable();
            //RxEn = uDMAChannelIsEnabled(Handle->ChannelIndexRx);
            if( !IntDisabled ) {
                //IntMasterEnable();
                //ROM_IntMasterEnable();
            }
            /*
            if( !uDMAChannelIsEnabled(Handle->ChannelIndexRx) &&
                    !uDMAChannelIsEnabled(Handle->ChannelIndexTx) &&
                    (SPIIntStatus(Base, false) & SPI_INT_DMARX) ) {
                break;
            }
             */

            if( !RxEn && SPIIntStatus(Base, false) & SPI_INT_DMARX ) {
                break;
            }

        }
        /*
        if( !IntDisabled ) {
            IntMasterEnable();
        }
         */
        //USEC_DELAY(1000);



        IntDisabled = IntMasterDisable();
        SPIDmaDisable(Base, SPI_RX_DMA | SPI_TX_DMA);
        SPIIntClear(Base, SPI_INT_DMARX);
        //SPIIntClear(Base, SPI_INT_DMATX);
        SPICSDisable(Base);
        SPIDisable(Base);
        if( !IntDisabled ) {
            IntMasterEnable();
        }



#endif
        SizeRemaining -= SizeChunk;
        if( SizeRemaining == 0 ) {
            break;
        }
        if( PtrRx ) {
            PtrRx = (void *) ((uint32_t) PtrRx + ((uint32_t) SizeChunk * Increment));
        }
        if( PtrTx ) {
            PtrTx = (void *) ((uint32_t) PtrTx + ((uint32_t) SizeChunk * Increment));
        }

    }
}
#endif

void Spi_TransferExt( SPI_INSTANCE_TypeDef SpiInstance, void *DataTx, void *DataRx, uint32_t Size ) {

    uint32_t Base = SpiBase[SpiInstance];
    if( (Size == 0) || (DataTx == NULL && DataRx == NULL) ) {
        return;
    }
#ifndef SPI_USE_DMA
    Spi_TransferPollingExt(Base,DataTx,DataRx,Size);
#else
    uint8_t  AlignMask;
    bool     BuffersAligned;
    tBoolean IntDisabled;
    SPI_HANDLE_TypeDef *Handle = Spi_GetHandle(Base);

    IntDisabled = IntMasterDisable();
    AlignMask = (Handle->FifoTriggerRx - 1);
    BuffersAligned = ((((uint32_t) DataRx & AlignMask) == 0) && (((uint32_t) DataTx & AlignMask) == 0));
    if( !IntDisabled ) {
        IntMasterEnable();
    }

    //PRINTF("Spi_Transfer: Size: %d, Data: %x, %x --> Aligned: %d\n", Size, DataTx, DataRx, BuffersAligned );

    if( (Size < 100) || !BuffersAligned ) {
        Spi_TransferPollingExt(Base,DataTx,DataRx,Size);
    } else {
        Spi_TransferDmaExt(Base,DataTx,DataRx,Size);
    }
#endif
}

