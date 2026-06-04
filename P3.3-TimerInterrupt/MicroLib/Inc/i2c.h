#ifndef _I2C_H_
#define _I2C_H_

#define I2C_OK      0
#define I2C_ERROR   1
void I2c_Init( void );
uint8_t I2c_Transmit( uint8_t SlaveAddr, uint8_t *DataTx, uint8_t SizeTx, uint8_t *DataRx, uint8_t SizeRx );
void I2c_SetTargetAddress( uint8_t TargetAddr );
void I2c_WriteDataSingle( uint8_t Data );
void I2c_WriteDataFirst( uint8_t Data );
void I2c_WriteDataNext( uint8_t Data );
void I2c_WriteDataLast( uint8_t Data );
void I2c_WriteDataStop( void );

uint8_t I2c_ReadDataSingle( void );
uint8_t I2c_ReadDataFirst( void );
uint8_t I2c_ReadDataNext( void );
uint8_t I2c_ReadDataLast( void );
void I2c_ReadDataStop( void );

#endif
