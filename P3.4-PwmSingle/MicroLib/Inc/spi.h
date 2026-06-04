#ifndef _SPI_H_
#define _SPI_H_

typedef enum {
    SPI_0, // General
    SPI_1  // For network processor
} SPI_INSTANCE_TypeDef;

void Spi_InitExt( SPI_INSTANCE_TypeDef Spi, uint32_t BitRate, uint8_t DataSize, uint8_t Pol, uint8_t Pha );
void Spi_CloseExt( SPI_INSTANCE_TypeDef Spi );
void Spi_TransferExt( SPI_INSTANCE_TypeDef Spi, void *DataTx, void *DataRx, uint32_t Size );

void Spi_Init( uint32_t BitRate, uint8_t DataSize, uint8_t Pol, uint8_t Pha );
void Spi_WriteData( uint32_t Data );
uint32_t Spi_ReadData( void );
uint8_t Spi_GetRxFlag( void );
uint8_t Spi_GetTxFlag( void );
#endif
