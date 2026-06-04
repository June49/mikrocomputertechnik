#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_ints.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/inc/hw_apps_rcm.h"
#include "driverlib/inc/hw_gprcm.h"
#include "driverlib/prcm.h"
#include "driverlib/gpio.h"
#include "driverlib/pin.h"
#include "driverlib/i2s.h"
#include "driverlib/rom.h"
#include "driverlib/interrupt.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/power.h"
#include "microlib/inc/delay.h"

#define I2S_USE_DMA
#define I2S_USE_INTERRUPT

#ifdef I2S_USE_DMA
#include "driverlib/inc/hw_mcspi.h"
#include "driverlib/inc/hw_udma.h"
#include "driverlib/udma.h"
#define MAX_DMA_TRANSFER_AMOUNT (1024)
#define DMA_CHUNK_SIZE            (16)   // Allows at most 16*1024 DMA transfers (each 2 or 4 byte)
#endif

//#define USEC_DELAY(x)           (ROM_UtilsDelayDirect(x*80/3))
//#define PAD_CONFIG_BASE (OCP_SHARED_BASE + OCP_SHARED_O_GPIO_PAD_CONFIG_0)
//#define PAD_RESET_STATE 0xC61

#define PinConfigMode(config)       (((config) >> 0) & 0xF)
#define PinConfigPin(config)        (((config) >> 4) & 0xFF)

#define I2S_PIN_02_McAFSX   (1<<4)|0xd
#define I2S_PIN_03_McACLK   (2<<4)|0x3
#define I2S_PIN_15_McAFSX  (14<<4)|0x7
#define I2S_PIN_17_McAFSX  (16<<4)|0x6
#define I2S_PIN_21_McAFSX  (20<<4)|0x2
#define I2S_PIN_45_McAXR0  (44<<4)|0x6
#define I2S_PIN_45_McAFSX  (44<<4)|0xc
#define I2S_PIN_50_McAXR0  (49<<4)|0x4
#define I2S_PIN_50_McAXR1  (49<<4)|0x6
#define I2S_PIN_52_McACLK  (51<<4)|0x2
#define I2S_PIN_52_McAXR0  (51<<4)|0x4
#define I2S_PIN_53_McACLK  (52<<4)|0x2
#define I2S_PIN_53_McAFSX  (52<<4)|0x3
#define I2S_PIN_60_McAXR1  (59<<4)|0x6
#define I2S_PIN_62_McACLKX (61<<4)|0xd
#define I2S_PIN_63_McAFSX  (62<<4)|0x7
#define I2S_PIN_64_McAXR0  (63<<4)|0x7
#define I2S_PIN_NO_CONFIG 0xffff

typedef struct {
    volatile uint32_t ChannelIndexRx;
    volatile uint32_t ChannelIndexTx;
    volatile uint8_t  DataSize;
    uint8_t  FifoTriggerRx;
    uint8_t  FifoTriggerTx;
    volatile uint8_t  TransferComplete;
    uint8_t *BufferTxPtr;
    uint32_t BufferTxSize; // in byte!
    void (*Callback)(uint8_t);
#ifdef I2S_USE_DMA
    struct {
        void *Ptr;
        uint16_t Size;
    } DmaChunkTx[DMA_CHUNK_SIZE];
    uint8_t DmaChunkTxCurrent;
    uint8_t DmaChunkTxCount;
#endif
} I2S_HANDLE_TypeDef;

static I2S_HANDLE_TypeDef I2sHandle;

/*
static I2S_HANDLE_TypeDef *I2s_GetHandle( uint32_t Base ) {
    if( Base == I2S_BASE ) {
        return &I2sHandle;
    } else {
        while(1);
    }
}
*/

#ifdef I2S_USE_DMA
static void I2s_ConfigDma( uint32_t Base, void *DataTx, uint32_t Size, bool isWrite) {
    uint32_t ChannelControlOptions;
    I2S_HANDLE_TypeDef *Handle = &I2sHandle; //I2s_GetHandle(Base);
    if (isWrite) {

        if( Handle->DataSize == 2 ) {
            ChannelControlOptions = UDMA_SIZE_16 | UDMA_CHCTL_SRCINC_16 | UDMA_DST_INC_NONE | UDMA_ARB_8;
        } else if( Handle->DataSize == 4 ) {
            ChannelControlOptions = UDMA_SIZE_32 | UDMA_CHCTL_SRCINC_32 | UDMA_DST_INC_NONE | UDMA_ARB_8;
        }

        //PRINTF("Config DMA for %d byte\n", Size );
        uint16_t SizeHalfRemaining;
        uint16_t SizeChunk;
        void *PtrChunk = DataTx;
        uint8_t i=0,n=0;
        for(n=0;n<2;n++) {
            SizeHalfRemaining = (Size/2)/Handle->DataSize;
            /*
            if(n==0) {
                PRINTF("First Half:\n");
            } else {
                PRINTF("Second Half:\n");
            }
            */

            while( SizeHalfRemaining > 0 ) {
                if( i >= DMA_CHUNK_SIZE ) {
                    PRINTF("Error: DMA transfer buffer too large (%d byte), not enough chunks!\n", Size );
                    break;
                }
                SizeChunk = SizeHalfRemaining;
                if( SizeChunk > MAX_DMA_TRANSFER_AMOUNT ) {
                    SizeChunk = MAX_DMA_TRANSFER_AMOUNT;
                }
                Handle->DmaChunkTx[i].Ptr = PtrChunk;
                Handle->DmaChunkTx[i].Size = SizeChunk;
                //PRINTF("   %d: %p, %d\n", i, PtrChunk, SizeChunk );
                SizeHalfRemaining -= SizeChunk;
                PtrChunk = (void*)((uint8_t*)PtrChunk + SizeChunk*Handle->DataSize);
                i++;
            }
        }
        Handle->DmaChunkTxCount = i;


        uDMAChannelControlSet(Handle->ChannelIndexTx, ChannelControlOptions);
        uDMAChannelControlSet(Handle->ChannelIndexTx | UDMA_ALT_SELECT, ChannelControlOptions);

        i = 0;
        uDMAChannelTransferSet(Handle->ChannelIndexTx,
                               UDMA_MODE_PINGPONG, Handle->DmaChunkTx[i].Ptr,
                               (void *)I2S_TX_DMA_PORT, Handle->DmaChunkTx[i].Size );
        i++;
        uDMAChannelTransferSet(Handle->ChannelIndexTx | UDMA_ALT_SELECT,
                               UDMA_MODE_PINGPONG, Handle->DmaChunkTx[i].Ptr,
                               (void *)I2S_TX_DMA_PORT, Handle->DmaChunkTx[i].Size );
        i++;
        Handle->DmaChunkTxCurrent = i;
        if( Handle->DmaChunkTxCurrent >= Handle->DmaChunkTxCount ) {
            Handle->DmaChunkTxCurrent = 0;
        }

        uDMAChannelAttributeEnable(Handle->ChannelIndexTx, UDMA_ATTR_USEBURST);
        uDMAChannelEnable(Handle->ChannelIndexTx);

        I2STxFIFOEnable(Base,8,1);
    }
#ifdef undef
    else {

        /* TX is always required so configure TX dma if 'read' is called first   */
        I2s_ConfigDma(Base, I2s_ZeroBuffer, sizeof(I2s_ZeroBuffer), true);

        //channelControlOptions = dmaRxConfig[object->dmaSize];

        if( Handle->DataSize == 2 ) {
            channelControlOptions = UDMA_SIZE_16 | UDMA_SRC_INC_NONE | UDMA_CHCTL_DSTINC_16 | UDMA_ARB_8;
        } else if( Handle->DataSize == 4 ) {
            channelControlOptions = UDMA_SIZE_32 | UDMA_SRC_INC_NONE | UDMA_CHCTL_DSTINC_32 | UDMA_ARB_8;
        }

        /* Setup ping-pong transfer */
        uDMAChannelControlSet(Handle->ChannelIndexRx, channelControlOptions);

        uDMAChannelTransferSet(Handle->ChannelIndexRx,
                               UDMA_MODE_PINGPONG, (void *)I2S_RX_DMA_PORT,
                               (void *)DataTx, ((Size / 2) / Divider));

        /* Pong Buffer */
        uDMAChannelControlSet(Handle->ChannelIndexRx | UDMA_ALT_SELECT, channelControlOptions);

        uDMAChannelTransferSet(Handle->ChannelIndexRx | UDMA_ALT_SELECT,
                               UDMA_MODE_PINGPONG, (void *)I2S_RX_DMA_PORT,
                               (void *)(((char *)DataTx) + (Size / 2)),
                               ((Size / 2) / Divider));

        uDMAChannelAttributeEnable(Handle->ChannelIndexRx, UDMA_ATTR_USEBURST);
        uDMAChannelEnable(Handle->ChannelIndexRx);

        /* Configure RX FIFO */
        I2SRxFIFOEnable(Base,8,1);
    }
#endif

}
#endif

#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
static void I2s_IsrGeneric( uint32_t Base ) {
    uint32_t            IntStatus;
    uint8_t i=0;

    I2S_HANDLE_TypeDef *Handle = &I2sHandle; //I2s_GetHandle(Base);
    IntStatus = I2SIntStatus(Base);
    if( IntStatus & I2S_STS_XDMA ) {
        I2SIntClear(Base,I2S_STS_XDMA);
        i = Handle->DmaChunkTxCurrent;
        if( Handle->Callback ) {
            uint8_t iPrev = i;
            if( iPrev > 0 ) {
                iPrev --;
            } else {
                iPrev = Handle->DmaChunkTxCount-1;
            }
            if( iPrev == 0 ) { // If previously loaded first entry (0) --> now transmitting first half  --> second half finished (2)
                Handle->Callback(2);
            }
            if( iPrev == (Handle->DmaChunkTxCount/2) ) {
                Handle->Callback(1);
            }
        }

        /* Check if ping is over */
        if (UDMA_MODE_STOP == uDMAChannelModeGet(Handle->ChannelIndexTx)){
            // First half transmitted, currently transmitting second half
            uDMAChannelTransferSet( Handle->ChannelIndexTx, UDMA_MODE_PINGPONG,
                                    (void *)Handle->DmaChunkTx[i].Ptr,
                                    (void *)I2S_TX_DMA_PORT, Handle->DmaChunkTx[i].Size);
        } else {
            // Second half transmitted, currently transmitting first half
            uDMAChannelTransferSet( Handle->ChannelIndexTx | UDMA_ALT_SELECT, UDMA_MODE_PINGPONG,
                                    (void *)Handle->DmaChunkTx[i].Ptr,
                                    (void *)I2S_TX_DMA_PORT, Handle->DmaChunkTx[i].Size);
        }
        Handle->DmaChunkTxCurrent ++;
        if( Handle->DmaChunkTxCurrent >= Handle->DmaChunkTxCount ) {
            Handle->DmaChunkTxCurrent = 0;
        }

    }

    /* Check if Rx DMA done interrupt */
#ifdef undef
    if( IntStatus & I2S_STS_RDMA ) {
        I2SIntClear(Base,I2S_STS_RDMA);
        /* Check if ping is over */
        if (UDMA_MODE_STOP == uDMAChannelModeGet(Handle->ChannelIndexRx)) {
            /* Get the next user buffer from the read queue*/
            object->currentReadBufDesc = (I2S_BufDesc *)List_get(&object->readActiveQueue);
            /* If no user read buffer use the empty buffer */
            if(NULL == object->currentReadBufDesc) {
                object->currentReadBufDesc = &I2SCC32XXDMA_emptyBufDesc;
            }
            MAP_uDMAChannelTransferSet(Handle->ChannelIndexRx,
                                       UDMA_MODE_PINGPONG,
                                       (void *)I2S_RX_DMA_PORT,
                                       (void *)object->currentReadBufDesc->bufPtr,
                                       ((object->currentReadBufDesc->bufSize / 2) / divider));

        } else {

            /* If prevReadBufDesc points to valid user buffer release it */
            if( (NULL != object->prevReadBufDesc) && (object->prevReadBufDesc != &I2SCC32XXDMA_emptyBufDesc) ){
                object->serialPinVars[object->readIndex].readWriteCallback(
                        (I2S_Handle)arg, object->prevReadBufDesc);
            }

            /* Setup the DMA control table alternate entry */
            MAP_uDMAChannelTransferSet( Handle->ChannelIndexRx | UDMA_ALT_SELECT,
                                        UDMA_MODE_PINGPONG, (void *)I2S_RX_DMA_PORT,
                                        (void *)((char*)object->currentReadBufDesc->bufPtr +
                                                (object->currentReadBufDesc->bufSize / 2)),
                                                ((object->currentReadBufDesc->bufSize / 2) / divider));

            /* Save pointer to issued buffer descriptor.*/
            object->prevReadBufDesc = object->currentReadBufDesc;
        }

        //DebugP_log2("I2S:(%p) Read finished, %d bytes read", hwAttrs->baseAddr, object->currentReadBufDesc->bufSize);
    }
#endif
}

void I2s_Isr(void) {
    I2s_IsrGeneric(I2S_BASE);
}
#endif

void I2s_Stop( void ) {
    uint32_t Base = I2S_BASE;
    I2S_HANDLE_TypeDef *Handle = &I2sHandle;

    I2SDisable(Base);
    uDMAChannelDisable(Handle->ChannelIndexRx);
    uDMAChannelDisable(Handle->ChannelIndexTx);
#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
    uint32_t IntNum = INT_I2S;
    I2SIntClear(Base,I2S_STS_XDMA | I2S_INT_RDMA);
    I2SIntDisable(Base, I2S_INT_XDMA | I2S_INT_RDMA);
    IntPendClear(IntNum);
    IntDisable(IntNum);
#endif
}

void I2s_StartTx( uint8_t *BufferTxPtr, uint32_t BufferTxSize, uint16_t SamplingFrequency ) {
    uint32_t Base = I2S_BASE;
    I2S_HANDLE_TypeDef *Handle = &I2sHandle;
    uint32_t OperationMode = I2S_MODE_TX_ONLY;
    uint32_t SlotConfig = 0;
    uint16_t SlotLength = 16;
    uint8_t NumChannels = 2;
    uint32_t BitClock;


#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
    uint32_t IntNum = INT_I2S;
#endif
    I2SDisable(Base);
    Power_Reset(Base);
    I2SSerializerConfig(Base, I2S_DATA_LINE_0, I2S_SER_MODE_TX, I2S_INACT_LOW_LEVEL);
    I2SSerializerConfig(Base, I2S_DATA_LINE_1, I2S_SER_MODE_DISABLE, I2S_INACT_LOW_LEVEL);

#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
    I2SIntClear(Base,I2S_STS_XDMA | I2S_INT_RDMA);
    I2SIntDisable(Base, I2S_INT_XDMA | I2S_INT_RDMA);
    IntPendClear(IntNum);
    IntEnable(IntNum);
    if( OperationMode == I2S_MODE_TX_ONLY ){
        I2SIntEnable(Base, I2S_INT_XDMA );
    } else {
        I2SIntEnable(Base, I2S_INT_XDMA | I2S_INT_RDMA);
    }
#endif

    if (SlotLength == 16) {
        SlotConfig = I2S_SLOT_SIZE_16;
        Handle->DataSize = 2;
    } else if (SlotLength == 24) {
        SlotConfig = I2S_SLOT_SIZE_24;
        Handle->DataSize = 4;
    }

    BitClock = (SamplingFrequency * SlotLength * NumChannels);
    PRCMI2SClockFreqSet(BitClock);
    I2SConfigSetExpClk(Base,BitClock,BitClock,SlotConfig | I2S_PORT_DMA);
    Handle->BufferTxPtr = BufferTxPtr;
    Handle->BufferTxSize = BufferTxSize;

    //PRINTF("I2s: Bitclock: %d, TxSize: %d\n", BitClock, BufferTxSize );

    if( OperationMode == I2S_MODE_TX_ONLY ){
        I2s_ConfigDma( Base, Handle->BufferTxPtr, Handle->BufferTxSize, true);
    } else{
        //I2s_ConfigDma( Base, I2s_EmptyBuffer, sizeof(I2s_EmptyBuffer), false);
    }

    I2SEnable(Base,OperationMode);
}

void I2s_Init( void (*Callback)(uint8_t) ) {

    uint32_t Base = I2S_BASE;
    uint16_t PinXr0  = I2S_PIN_NO_CONFIG;
    uint16_t PinXr1  = I2S_PIN_NO_CONFIG;
    uint16_t PinClkx = I2S_PIN_NO_CONFIG;
    uint16_t PinClk  = I2S_PIN_NO_CONFIG;
    uint16_t PinFsx  = I2S_PIN_NO_CONFIG;

    I2S_HANDLE_TypeDef *Handle = &I2sHandle;
#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
    uint32_t IntNum = INT_I2S;
    void (*Isr)(void) = I2s_Isr;
#endif

    //PinXr1  = I2S_PIN_50_McAXR1;  // Not used
    //PinClkx = I2S_PIN_62_McACLKX; // Not used
    PinXr0  = I2S_PIN_50_McAXR0;
    PinClk  = I2S_PIN_03_McACLK;
    PinFsx  = I2S_PIN_53_McAFSX;

#ifdef I2S_USE_DMA
    Handle->ChannelIndexRx = UDMA_CH4_I2S_RX;
    Handle->ChannelIndexTx = UDMA_CH5_I2S_TX;
#endif
    Power_ClockEnable(Base);
    I2SDisable(Base);
    Power_Reset(Base);
    if( PinXr0 != I2S_PIN_NO_CONFIG ) {
        PinTypeI2S(PinConfigPin(PinXr0), PinConfigMode(PinXr0));
    }
    if( PinXr1 != I2S_PIN_NO_CONFIG ) {
        PinTypeI2S(PinConfigPin(PinXr1), PinConfigMode(PinXr1));
    }
    if( PinClkx != I2S_PIN_NO_CONFIG ) {
        PinTypeI2S(PinConfigPin(PinClkx), PinConfigMode(PinClkx));
    }
    if( PinClk != I2S_PIN_NO_CONFIG ) {
        PinTypeI2S(PinConfigPin(PinClk), PinConfigMode(PinClk));
    }
    if( PinFsx != I2S_PIN_NO_CONFIG ) {
        PinTypeI2S(PinConfigPin(PinFsx), PinConfigMode(PinFsx));
    }

    //I2SSerializerConfig(Base, I2S_DATA_LINE_0, I2S_SER_MODE_TX, I2S_INACT_LOW_LEVEL);
    //I2SSerializerConfig(Base, I2S_DATA_LINE_1, I2S_SER_MODE_DISABLE, I2S_INACT_LOW_LEVEL);

#if defined(I2S_USE_DMA) && defined(I2S_USE_INTERRUPT)
    //I2SIntClear(Base,I2S_STS_XDMA | I2S_INT_RDMA);
    //I2SIntDisable(Base, I2S_INT_XDMA | I2S_INT_RDMA);
    IntPendClear(IntNum);
    IntDisable(IntNum);
    IntRegister(IntNum,Isr);
    IntPrioritySet(IntNum, INT_PRIORITY_LVL_0);
    /*
    IntEnable(IntNum);
    if( OperationMode == I2S_MODE_TX_ONLY ){
        I2SIntEnable(Base, I2S_INT_XDMA );
    } else {
        I2SIntEnable(Base, I2S_INT_XDMA | I2S_INT_RDMA);
    }
     */
#endif

    uDMAChannelAssign(Handle->ChannelIndexRx);
    uDMAChannelAttributeDisable(Handle->ChannelIndexRx, UDMA_ATTR_ALTSELECT);
    uDMAChannelAssign(Handle->ChannelIndexTx);
    uDMAChannelAttributeDisable(Handle->ChannelIndexTx, UDMA_ATTR_ALTSELECT);
    Handle->Callback = Callback;
}
