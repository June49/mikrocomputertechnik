#ifndef _UART_H_
#define _UART_H_

typedef enum {
    UART_0 = 0,
    UART_1
} UART_INSTANCE_TypeDef;

uint8_t Uart_GetWriteFlag( UART_INSTANCE_TypeDef Uart );
uint8_t Uart_GetReadFlag( UART_INSTANCE_TypeDef Uart);
void Uart_WriteData( UART_INSTANCE_TypeDef Uart, uint8_t Data );
uint8_t Uart_ReadData( UART_INSTANCE_TypeDef Uart );

void Uart_EnableRxIrq( UART_INSTANCE_TypeDef Uart );
void Uart_DisableRxIrq( UART_INSTANCE_TypeDef Uart );
void Uart_EnableTxIrq( UART_INSTANCE_TypeDef Uart );
void Uart_DisableTxIrq( UART_INSTANCE_TypeDef Uart );

uint8_t Uart_GetRxFlag( UART_INSTANCE_TypeDef Uart );
uint8_t Uart_GetTxFlag( UART_INSTANCE_TypeDef Uart );

uint8_t Uart_GetRxIrqFlag( UART_INSTANCE_TypeDef Uart );
void Uart_ClearRxIrqFlag( UART_INSTANCE_TypeDef Uart );

uint8_t Uart_GetTxIrqFlag( UART_INSTANCE_TypeDef Uart );
void Uart_ClearTxIrqFlag( UART_INSTANCE_TypeDef Uart );

void Uart_Init( UART_INSTANCE_TypeDef Uart, uint32_t Baudrate );
void Uart_PrintfTest( void );

void Uart_GetBtName( char *Name, uint16_t Size );

//#define PRINTF_OWN
#define PRINTF_LIBC

#ifdef PRINTF_LIBC
#include <stdio.h>
#define PRINTF printf
#define SPRINTF sprintf
#define SNPRINTF snprintf
#define VSNPRINTF vsnprintf
#endif

#ifdef PRINTF_OWN
#include "xprintf.h"
#define PRINTF xprintf
#define SPRINTF xsprintf
#define SNPRINTF xnsprintf
#define VSNPRINTF xvsnprintf
#endif

#endif
