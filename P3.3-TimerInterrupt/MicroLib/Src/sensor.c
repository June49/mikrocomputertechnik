#include <stdbool.h>
#include <stdint.h>
#include "microlib/inc/i2c.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/system.h"
#include "microlib/inc/sensor.h"
#define TSL2572_I2C_ADDR   0x39
#define TSL2572_ATIME     2730  // 27.3ms
#define TSL2572_GAIN        1
#define TSL2572_GA          1


uint8_t LightSensor_Init( void ) {
    uint8_t         txBuffer[4];
    uint8_t         rxBuffer[1];
    txBuffer[0] = (1<<7)|(1<<5)|0;
    txBuffer[1] = (1<<1)|(1<<0); // Enabled register: bit 1: ALS enable, bit 0: power on
    txBuffer[2] = 0xf6; // ALS time register: time: 27.3ms
    txBuffer[3] = 0xff; // Wait time register: time: 2.73ms

    if( I2c_Transmit(TSL2572_I2C_ADDR,txBuffer,4,rxBuffer,0) != I2C_OK ) {
        PRINTF("Error: Can't init light sensor!\n");
        return SENSOR_ERROR;
    }

    return SENSOR_OK;
}

uint8_t LightSensor_Read( int16_t *Lux ) {
    uint8_t         txBuffer[1];
    uint8_t         rxBuffer[4];
    uint16_t CH0, CH1;
    int16_t Lux1, Lux2;
    txBuffer[0] = (1 << 7)|(1<<5)|0x14;

    if( I2c_Transmit(TSL2572_I2C_ADDR,txBuffer,1,rxBuffer,4) != I2C_OK ) {
        PRINTF("Error: Can't read from light sensor!\n");
        return SENSOR_ERROR;
    }

    CH0 = rxBuffer[0] | (rxBuffer[1]<<8);
    CH1 = rxBuffer[2] | (rxBuffer[3]<<8);

    Lux1 = (100*CH0-187*CH1)*TSL2572_GA*60/(TSL2572_ATIME*TSL2572_GAIN);
    Lux2 = ( 63*CH0-100*CH1)*TSL2572_GA*60/(TSL2572_ATIME*TSL2572_GAIN);
    *Lux = Lux1;
    if( *Lux < Lux2 ) {
        *Lux = Lux2;
    }
    return SENSOR_OK;
}


#define MMA8452Q_I2C_ADDR  0x1d
//#define MMA8452Q_I2C_ADDR  0x1e

uint8_t AccelSensor_Init( void )
{
    uint8_t         txBuffer[2];
    uint8_t         rxBuffer[1];
    txBuffer[0] = 0x2a;
    txBuffer[1] = 0x03;

    if( I2c_Transmit(MMA8452Q_I2C_ADDR,txBuffer,2,rxBuffer,0) != I2C_OK ) {
        PRINTF("Error: Can't init accel sensor!\n");
        return SENSOR_ERROR;
    }
    return SENSOR_OK;
}

uint8_t AccelSensor_Read( int8_t *CWx, int8_t *CWy, int8_t *CWz )
{
    uint8_t         txBuffer[1];
    uint8_t         rxBuffer[3];
    txBuffer[0] = 1;

    if( I2c_Transmit(MMA8452Q_I2C_ADDR,txBuffer,1,rxBuffer,3) != I2C_OK ) {
        PRINTF("Error: Can't read from accel sensor!\n");
        return SENSOR_ERROR;
    }
    *CWx = rxBuffer[0];
    *CWy = rxBuffer[1];
    *CWz = rxBuffer[2];
    return SENSOR_OK;
}





#define SHT31_I2C_ADDR               0x44
#define SHT31_MEAS_HIGHREP_STRETCH 0x2C06
#define SHT31_MEAS_MEDREP_STRETCH  0x2C0D
#define SHT31_MEAS_LOWREP_STRETCH  0x2C10
#define SHT31_MEAS_HIGHREP         0x2400
#define SHT31_MEAS_MEDREP          0x240B
#define SHT31_MEAS_LOWREP          0x2416
#define SHT31_READSTATUS           0xF32D
#define SHT31_CLEARSTATUS          0x3041
#define SHT31_SOFTRESET            0x30A2
#define SHT31_HEATEREN             0x306D
#define SHT31_HEATERDIS            0x3066

static uint8_t TempHumSensor_State = 0;
static uint8_t TempHumSensor_DataValid = 0;
static uint32_t TempHumSensor_Time = 0;

static uint8_t TempHumSensor_WriteCommand(uint16_t cmd)
{
    uint8_t         txBuffer[2];
    uint8_t         rxBuffer[1];
    txBuffer[0] = cmd >> 8;
    txBuffer[1] = cmd & 0xFF;

    if( I2c_Transmit(SHT31_I2C_ADDR,txBuffer,2,rxBuffer,0) != I2C_OK ) {
        PRINTF("Error: Can't write command to temp+hum sensor!\n");
        return SENSOR_ERROR;
    }
    return SENSOR_OK;
}

uint8_t TempHumSensor_Init( void ) {
    return TempHumSensor_WriteCommand(SHT31_SOFTRESET);
}

static uint8_t TempHumSensor_Crc8(const uint8_t *data, int len) {
    const uint8_t POLYNOMIAL = 0x31;
    uint8_t crc = 0xFF;
    int i,j;
    for ( j = len; j; --j ) {
        crc ^= *data++;

        for ( i = 8; i; --i ) {
            crc = ( crc & 0x80 ) ? (crc << 1) ^ POLYNOMIAL : (crc << 1);
        }
    }
    return crc;
}
uint8_t TempHumSensor_Read( int16_t *Temp, uint16_t *Hum ) {
    if( TempHumSensor_State == 0 ) {
        // State 0: send read command
        TempHumSensor_WriteCommand(SHT31_MEAS_HIGHREP);
        TempHumSensor_Time = GetTick();
        TempHumSensor_State = 1;
        if( TempHumSensor_DataValid == 0 ) {
            return SENSOR_ERROR;
        } else {
            return SENSOR_OK;
        }
    } else if( TempHumSensor_State == 1 ) {
        // State 1: 500 ms after state 0: read temp and humidity
        if( (GetTick()-TempHumSensor_Time)<500 ) {
            if( TempHumSensor_DataValid == 0 ) {
                return SENSOR_ERROR;
            } else {
                return SENSOR_OK;
            }
        } else {
            TempHumSensor_State = 0;
            TempHumSensor_DataValid = 0;
            // Read temp and humidity every 500 ms:

            uint8_t  rxBuffer[6];
            uint8_t  txBuffer[1];

            if( I2c_Transmit(SHT31_I2C_ADDR,txBuffer,0,rxBuffer,6) != I2C_OK ) {
                return SENSOR_ERROR;
            }
            uint16_t ST, SRH;
            ST = rxBuffer[0];
            ST <<= 8;
            ST |= rxBuffer[1];

            if (rxBuffer[2] != TempHumSensor_Crc8(rxBuffer, 2)) {
                PRINTF("TempHumSensor: CRC Error!\n");
                return SENSOR_ERROR;
            }

            SRH = rxBuffer[3];
            SRH <<= 8;
            SRH |= rxBuffer[4];

            if (rxBuffer[5] != TempHumSensor_Crc8(rxBuffer+3, 2)) {
                PRINTF("TempHumSensor: CRC Error!\n");
                return SENSOR_ERROR;
            }

            int32_t stemp = (int32_t)ST*100;
            stemp *= (int32_t)175;
            stemp /= (int32_t)0xffff;
            stemp = (int32_t)-45*100 + stemp;
            *Temp = stemp;

            uint32_t shum = (uint32_t)SRH*100;
            shum /= 0xFFFF;
            *Hum = shum;

            TempHumSensor_DataValid = 1;
            return SENSOR_OK;
        }
    }
    return SENSOR_OK;
}

