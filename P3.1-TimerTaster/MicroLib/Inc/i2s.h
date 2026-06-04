#ifndef _I2S_H_
#define _I2S_H_
void I2s_Init( void (*Callback)(uint8_t) );
void I2s_StartTx( uint8_t *BufferTxPtr, uint32_t BufferTxSize, uint16_t SamplingFrequency );
void I2s_Stop( void );
#endif
