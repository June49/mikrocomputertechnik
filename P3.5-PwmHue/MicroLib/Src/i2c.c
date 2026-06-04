#include <stdbool.h>
#include <stdint.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/pin.h"
#include "driverlib/i2c.h"
#include "driverlib/inc/hw_i2c.h"
#include "microlib/inc/system.h"
#include "microlib/inc/power.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/i2c.h"
#include "microlib/inc/delay.h"

#ifndef I2C_MASTER_CMD_BURST_RECEIVE_START_NACK
#define I2C_MASTER_CMD_BURST_RECEIVE_START_NACK  I2C_MASTER_CMD_BURST_SEND_START
#endif

#ifndef I2C_MASTER_CMD_BURST_RECEIVE_STOP
#define I2C_MASTER_CMD_BURST_RECEIVE_STOP        I2C_MASTER_CMD_BURST_RECEIVE_ERROR_STOP
#endif

#ifndef I2C_MASTER_CMD_BURST_RECEIVE_CONT_NACK
#define I2C_MASTER_CMD_BURST_RECEIVE_CONT_NACK   I2C_MASTER_CMD_BURST_SEND_CONT
#endif

#define I2C_PIN_01_I2C_SCL  ( 0<<4)|0x1
#define I2C_PIN_02_I2C_SDA  ( 1<<4)|0x1
#define I2C_PIN_03_I2C_SCL  ( 2<<4)|0x5
#define I2C_PIN_04_I2C_SDA  ( 3<<4)|0x5
#define I2C_PIN_05_I2C_SCL  ( 4<<4)|0x5
#define I2C_PIN_06_I2C_SDA  ( 5<<4)|0x5
#define I2C_PIN_16_I2C_SCL  (15<<4)|0x9
#define I2C_PIN_17_I2C_SDA  (16<<4)|0x9

#define PIN_CONFIG_PIN_NUMBER(Config)  (((Config)>>4) & 0xFF)
#define PIN_CONFIG_PIN_MODE(Config)    (((Config)>>0) & 0x0F)

typedef enum {
    I2C_MODE_IDLE = 0,
    I2C_MODE_WRITE,
    I2C_MODE_READ,
} I2C_MODE_TypeDef;

typedef struct {
    uint32_t I2cBase;
    uint8_t CountTx;
    uint8_t *PtrTx;
    uint8_t CountRx;
    uint8_t *PtrRx;
    uint8_t SlaveAddress;
    I2C_MODE_TypeDef Mode;
    bool TransferComplete;
    uint32_t Status;
} I2C_HANDLE_TypeDef;

static I2C_HANDLE_TypeDef I2c_Handle;

void I2c_Init( void ) {
    uint32_t ClkPin  = I2C_PIN_16_I2C_SCL;
    uint32_t DataPin = I2C_PIN_17_I2C_SDA;

    uint32_t BaseAddress = I2CA0_BASE;

    I2c_Handle.I2cBase = I2CA0_BASE;

    Power_ClockEnable(BaseAddress);
    I2CMasterDisable(BaseAddress);

    PinTypeI2C(PIN_CONFIG_PIN_NUMBER(ClkPin), PIN_CONFIG_PIN_MODE(ClkPin));
    PinTypeI2C(PIN_CONFIG_PIN_NUMBER(DataPin), PIN_CONFIG_PIN_MODE(ClkPin));

    // Last argument: false-->I2C_freq=100kHz, true-->I2C_freq=400kHz
    I2CMasterInitExpClk(BaseAddress, CPU_CLOCK_HZ, true);
    //I2CMasterInitExpClk(BaseAddress, CPU_CLOCK_HZ, false);

    //I2CMasterIntClear(BaseAddress);
    I2CMasterEnable(BaseAddress);
    //I2CMasterIntEnable(BaseAddress);
}

//#define I2C_TRACE  PRINTF

#define I2C_TRACE(x) if(0){ PRINTF(x); }

static void I2c_Process( I2C_HANDLE_TypeDef *I2c_Handle )
{
    uint32_t BaseAddress = I2c_Handle->I2cBase;

    //errStatus = I2CMasterErr(BaseAddress);
    //if ((errStatus == I2C_MASTER_ERR_NONE) || (I2c_Handle->Mode == I2C_ERROR)) {
    switch (I2c_Handle->Mode) {
    case I2C_MODE_IDLE:
        I2C_TRACE("I2c: mode idle\n");
        I2c_Handle->TransferComplete = 1;
        break;

    case I2C_MODE_WRITE:
        I2C_TRACE("I2c: mode write\n");
        I2c_Handle->CountTx --;
        if (I2c_Handle->CountTx) {
            I2CMasterDataPut(BaseAddress, *I2c_Handle->PtrTx);
            I2c_Handle->PtrTx++;
            if ((I2c_Handle->CountTx < 2) && !(I2c_Handle->CountRx)) {
                I2c_Handle->Mode = I2C_MODE_IDLE;
                I2C_TRACE("  Tx finish\n");
                I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_SEND_FINISH);
            } else {
                I2C_TRACE("  Tx cont\n");
                I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_SEND_CONT);
            }
        } else {
            if (I2c_Handle->CountRx) {
                I2c_Handle->Mode = I2C_MODE_READ;
                I2CMasterSlaveAddrSet(BaseAddress, I2c_Handle->SlaveAddress, true);
                if (I2c_Handle->CountRx > 1) {
                    I2C_TRACE("  Rx start\n");
                    I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_START);
                } else {
                    I2C_TRACE("  Rx start nack\n");
                    I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_START_NACK);
                }
            } else {
                I2c_Handle->Mode = I2C_MODE_IDLE;
                I2C_TRACE("  Stop\n");
                I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_STOP);
            }
        }
        break;

    case I2C_MODE_READ:
        I2C_TRACE("I2c: mode read\n");
        *I2c_Handle->PtrRx = I2CMasterDataGet(BaseAddress);
        I2c_Handle->PtrRx++;
        I2c_Handle->CountRx--;
        if (I2c_Handle->CountRx) {
            if (I2c_Handle->CountRx > 1) {
                I2C_TRACE("  Rx cont\n");
                I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_CONT);
            } else {
                I2C_TRACE("  Rx cont nack\n");
                I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_CONT_NACK);
            }
        } else {
            I2C_TRACE("  Rx stop\n");
            I2c_Handle->Mode = I2C_MODE_IDLE;
            I2CMasterControl(BaseAddress, I2C_MASTER_CMD_BURST_RECEIVE_STOP);
        }
        break;
    }
}

static uint32_t I2c_ReadStatus( uint32_t Base ) {
    return HWREG( Base + I2C_O_MCS);
}

uint8_t I2c_Transmit( uint8_t SlaveAddr, uint8_t *DataTx, uint8_t SizeTx, uint8_t *DataRx, uint8_t SizeRx ) {

    uint8_t Ret = I2C_OK;
    I2c_Handle.PtrTx = DataTx;
    I2c_Handle.CountTx = SizeTx;
    I2c_Handle.PtrRx = DataRx;
    I2c_Handle.CountRx = SizeRx;
    I2c_Handle.SlaveAddress = SlaveAddr;
    I2c_Handle.TransferComplete = 0;

    if( SizeTx > 0 ) {
        I2C_TRACE("I2c: start tx\n");
        I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, SlaveAddr, false);
        I2CMasterDataPut(I2c_Handle.I2cBase, *I2c_Handle.PtrTx );
        I2c_Handle.PtrTx ++;
        I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_START);
        I2c_Handle.Mode = I2C_MODE_WRITE;

    } else {
        I2C_TRACE("I2c: start rx\n");
        I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, SlaveAddr,  true);
        I2c_Handle.Mode = I2C_MODE_READ;
        if (SizeRx <= 1) {
            I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_START_NACK);
        }  else {
            I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_START);
        }
    }

    uint32_t Timeout = 0;
    uint32_t Status;

    while(!I2c_Handle.TransferComplete) {
        Timeout = 0;
        while(1) {
            Status = I2c_ReadStatus(I2c_Handle.I2cBase); // Read from MCS register clears error bits --> read only once!
            if( Status & I2C_MCS_ERROR ) {
                if( Status & I2C_MCS_ADRACK ) {
                    I2C_TRACE("I2C: Error: Address acknowledge!\n");
                    Ret = I2C_ERROR;
                }
                if( Status & I2C_MCS_ACK ) {
                    I2C_TRACE("I2C: Error: Data acknowledge!\n");
                    Ret = I2C_ERROR;
                }
                if( Status & I2C_MCS_ARBLST ) {
                    I2C_TRACE("I2C: Error: Arbitration lost!\n");
                    Ret = I2C_ERROR;
                }
                if( Status & I2C_MCS_CLKTO ) {
                    I2C_TRACE("I2C: Error: Clock timeout!\n");
                    Ret = I2C_ERROR;
                }
            }
            if( !(Status & I2C_MCS_BUSY) ) {
                break;
            }

            Timeout ++;
            if( Timeout > 100000 ) {
                Ret = I2C_ERROR;
                break;
            }
        }

        // In case of error: send stop:
        if( Ret == I2C_ERROR) {
            if( I2c_Handle.Mode == I2C_MODE_WRITE ) {
                I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_ERROR_STOP);
            } else {
                I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_ERROR_STOP);
            }
            break;
        }

        I2c_Process(&I2c_Handle);
    }

    // Last busy check without error handling:
    Timeout = 0;
    while(I2CMasterBusy(I2c_Handle.I2cBase)) {
        Timeout ++;
        if( Timeout > 100000 ) {
            Ret = I2C_ERROR;
            break;
        }
    }

    return Ret;

}

static void I2c_WaitBusy( void ) {
    //uint16_t i;
    //for(i=0;i<100;i++);
    DelayUs(10);
    while(I2CMasterBusy(I2c_Handle.I2cBase));
//    I2c_Handle.Status = I2c_ReadStatus( I2c_Handle.I2cBase );
}

uint32_t I2c_GetError( void ) {
    //return I2CMasterErr( I2c_Handle.I2cBase );
    return I2c_ReadStatus( I2c_Handle.I2cBase );
    //return I2c_Handle.Status;
}

void I2c_SetTargetAddress( uint8_t TargetAddr ) {
    I2c_Handle.SlaveAddress = TargetAddr;
}

void I2c_WriteDataSingle( uint8_t Data ) {
    I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, I2c_Handle.SlaveAddress, false);
    I2CMasterDataPut(I2c_Handle.I2cBase, Data );
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_SINGLE_SEND); // 0x07 = 00111
    //I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_START); // 0x03 = 00011
    I2c_WaitBusy();
}

void I2c_WriteDataFirst( uint8_t Data ) {
    I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, I2c_Handle.SlaveAddress, false);
    I2CMasterDataPut(I2c_Handle.I2cBase, Data );
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_START); // 0x03 = 00011
    I2c_WaitBusy();
}

void I2c_WriteDataNext( uint8_t Data ) {
    I2CMasterDataPut(I2c_Handle.I2cBase, Data );
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_CONT);  // 0x01 = 00001
    I2c_WaitBusy();

}
void I2c_WriteDataLast( uint8_t Data ) {
    I2CMasterDataPut(I2c_Handle.I2cBase, Data );
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_FINISH);  // 0x05 = 00101
    I2c_WaitBusy();
}

void I2c_WriteDataStop( void ) {
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_STOP);   // 0x04 = 00100
    I2c_WaitBusy();
}

uint8_t I2c_ReadDataSingle( void ) {
    uint8_t Data;
    I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, I2c_Handle.SlaveAddress, true);
    //I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_START_NACK); // 0x03 = 00011
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_SINGLE_SEND); // 0x07 = 00111
    I2c_WaitBusy();
    Data = I2CMasterDataGet(I2c_Handle.I2cBase);
    return Data;
}

uint8_t I2c_ReadDataFirst( void ) {
    uint8_t Data;
    I2CMasterSlaveAddrSet(I2c_Handle.I2cBase, I2c_Handle.SlaveAddress, true);
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_START); // 0x0b = 01011
    I2c_WaitBusy();
    Data = I2CMasterDataGet(I2c_Handle.I2cBase);
    return Data;
}

uint8_t I2c_ReadDataNext( void ) {
    uint8_t Data;
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_CONT); // 0x09 = 01001
    I2c_WaitBusy();
    Data = I2CMasterDataGet(I2c_Handle.I2cBase);
    return Data;
}

uint8_t I2c_ReadDataLast( void ) {
    uint8_t Data;
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_SEND_FINISH); // 0x05 = 00101
    I2c_WaitBusy();
    Data = I2CMasterDataGet(I2c_Handle.I2cBase);
    return Data;
}

void I2c_ReadDataStop( void ) {
    I2CMasterControl(I2c_Handle.I2cBase, I2C_MASTER_CMD_BURST_RECEIVE_STOP); // 0x04 = 00100
    I2c_WaitBusy();
}
