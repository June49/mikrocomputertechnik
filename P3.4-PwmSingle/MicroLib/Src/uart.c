#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/uart.h"
#include "driverlib/pin.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/power.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/system.h"
#include "microlib/inc/delay.h"

#define UART_PIN_01_UART1_TX  ( 0<<4) | 0x7
#define UART_PIN_02_UART1_RX  ( 1<<4) | 0x7
#define UART_PIN_03_UART0_TX  ( 2<<4) | 0x7
#define UART_PIN_04_UART0_RX  ( 3<<4) | 0x7
#define UART_PIN_07_UART1_TX  ( 6<<4) | 0x5
#define UART_PIN_08_UART1_RX  ( 7<<4) | 0x5
#define UART_PIN_16_UART1_TX  (15<<4) | 0x2
#define UART_PIN_17_UART1_RX  (16<<4) | 0x2
#define UART_PIN_45_UART0_RX  (44<<4) | 0x9
#define UART_PIN_45_UART1_RX  (44<<4) | 0x2
#define UART_PIN_53_UART0_TX  (52<<4) | 0x9
#define UART_PIN_55_UART0_TX  (54<<4) | 0x3
#define UART_PIN_55_UART1_TX  (54<<4) | 0x6
#define UART_PIN_57_UART0_RX  (56<<4) | 0x3
#define UART_PIN_57_UART1_RX  (56<<4) | 0x6
#define UART_PIN_58_UART1_TX  (57<<4) | 0x6
#define UART_PIN_59_UART1_RX  (58<<4) | 0x6
#define UART_PIN_62_UART0_TX  (61<<4) | 0xB

static const uint32_t UartBase[] = {
                                    UARTA0_BASE,
                                    UARTA1_BASE
};

uint8_t Uart_GetWriteFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    return UARTSpaceAvail(Base);
}
uint8_t Uart_GetReadFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    return UARTCharsAvail(Base);
}
void Uart_WriteData( UART_INSTANCE_TypeDef UartInstance, uint8_t Data ) {
    uint32_t Base = UartBase[UartInstance];
    UARTCharPutNonBlocking(Base,Data);
}
uint8_t Uart_ReadData( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    int32_t Char = UARTCharGetNonBlocking(Base);
    if( Char >= 0 ) {
        return Char&0xff;
    } else {
        return 0;
    }
}
void Uart_EnableRxIrq( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntEnable( Base, UART_INT_RX );
}
void Uart_DisableRxIrq( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntDisable( Base, UART_INT_RX );
}
void Uart_EnableTxIrq( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntEnable( Base, UART_INT_TX );
}
void Uart_DisableTxIrq( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntDisable( Base, UART_INT_TX );
}
uint8_t Uart_GetRxFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    if( UARTCharsAvail(Base) == true ) {
        return 1;
    }
    return 0;
}
uint8_t Uart_GetRxIrqFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    if( UARTIntStatus(Base, true) & UART_INT_RX ) {
        return 1;
    }
    return 0;
}
void Uart_ClearRxIrqFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntClear(Base, UART_INT_RX);
}
uint8_t Uart_GetTxFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    if( UARTSpaceAvail(Base) == true ) {
        return 1;
    }
    return 0;
}
uint8_t Uart_GetTxIrqFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    if( UARTIntStatus(Base, true) & UART_INT_TX ) {
        return 1;
    }
    return 0;
}
void Uart_ClearTxIrqFlag( UART_INSTANCE_TypeDef UartInstance ) {
    uint32_t Base = UartBase[UartInstance];
    UARTIntClear(Base, UART_INT_TX);
}

static void Uart_PutsBt( const char *Str ) {
    const char *Ptr=Str;
    while(*Ptr){
        Uart_WriteData(UART_1, *Ptr );
        while(!Uart_GetWriteFlag(UART_1));
        Ptr++;
    }
}

void Uart_GetBtName( char *Name, uint16_t Size ) {
    uint8_t n;
    uint16_t i;
    char *Ptr;
    uint32_t Timeout;
    for(n=0;n<10;n++){
        Uart_PutsBt("$$$");
        DelayMs(10);
        Uart_ReadData(UART_1); // Remove last received char from receive buffer

        Uart_PutsBt("GN\n");
        Ptr = Name;
        *Ptr = 0;
        i = 0;
        Timeout=1000000;  // About 1 second
        while( 1 ) {
            if( Uart_GetReadFlag(UART_1) ) {
                char Rx = Uart_ReadData(UART_1);
                if( Rx == '\r' || Rx == '\n' ) {
                    break;
                }
                *Ptr = Rx;
                Ptr ++;
                *Ptr = 0; // always add null termination
                i++;
                if( i >= Size-1 ) {
                    break;
                }
                if( !strcmp(Name,"%REBOOT%") ) { // Abort if reboot detected
                    break;
                }
            }
            Timeout --;
            if( Timeout == 0 ) {
                break;
            }
        }

        DelayMs(10);
        Uart_PutsBt("---\n");
        DelayMs(100);
        Uart_ReadData(UART_1);
        if( Timeout == 0 || strcmp(Name,"%REBOOT%") ) { // Abort if timeout or not reboot detected!
            break;
        }
    }
}

#ifdef PRINTF_LIBC
int fputc(int _c, register FILE *_fp) {
    UARTCharPut(UARTA0_BASE,_c);
    return((unsigned char)_c);
}

int fputs(const char *_ptr, register FILE *_fp) {
    int len=0;
    while( *_ptr ) {
        UARTCharPut(UARTA0_BASE,*_ptr);
        _ptr++;
        len++;
    }
    return len;
}
#endif

void Uart_Init( UART_INSTANCE_TypeDef UartInstance, uint32_t Baudrate ) {
    uint32_t Base = UartBase[UartInstance];
    uint16_t RxPin;
    uint16_t TxPin;
    if( Base == UARTA0_BASE ) {
        RxPin = UART_PIN_57_UART0_RX;
        TxPin = UART_PIN_55_UART0_TX;
    } else if( Base == UARTA1_BASE ) {
        RxPin = UART_PIN_08_UART1_RX;
        TxPin = UART_PIN_07_UART1_TX;
    }
    Power_ClockEnable(Base);

    PinTypeUART((RxPin>>4) & 0xff, (RxPin) & 0xf );
    PinTypeUART((TxPin>>4) & 0xff, (TxPin) & 0xf );

    UARTIntClear(Base, UART_INT_TX | UART_INT_RX | UART_INT_RT);
    UARTEnable(Base);

    //UARTFIFOLevelSet(Base, UART_FIFO_TX1_8, UART_FIFO_RX1_8);
    UARTFlowControlSet(Base, UART_FLOWCONTROL_NONE);

    UARTConfigSetExpClk(Base, CPU_CLOCK_HZ, Baudrate, UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);

    UARTFIFODisable(Base); // Disable FIFO after UARTConfigSetExpClk, because the FIFO is enabled there
#ifdef PRINTF_OWN
    if( Base == UARTA0_BASE ) {
        xdev_out(Uart_PutChar);
    }
#endif
    //PRINTF("####################\n");
}

void Uart_PrintfTest( void ) {
    int8_t i8;
    int16_t i16;
    int32_t i32;
    int64_t i64;

    i8 = -1;
    PRINTF("i8  (expected:                   -1): %11d, %11ld, %x, %lx\n", i8, i8, i8, i8);
    i8 = -128;
    PRINTF("i8  (expected:                 -128): %11d, %11ld, %x, %lx\n", i8, i8, i8, i8);

    i16 = -1;
    PRINTF("i16 (expected:                   -1): %11d, %11ld, %x, %lx\n", i16, i16, i16, i16);
    i16 = -32768;
    PRINTF("i16 (expected:               -32768): %11d, %11ld, %x, %lx\n", i16, i16, i16, i16);

    i32 = -1;
    PRINTF("i32 (expected:                   -1): %11d, %11ld, %x, %lx\n", i32, i32, i32, i32);
    i32 = -2147483648;
    PRINTF("i32 (expected:          -2147483648): %11d, %11ld, %x, %lx\n", i32, i32, i32, i32);

    i64 = -1;
    PRINTF("i64 (expected:                   -1): %20lld, %llx\n", i64, i64);
    i64 = -9223372036854775808;
    PRINTF("i64 (expected: -9223372036854775808): %20lld, %llx\n", i64, i64);

    uint32_t u8;
    u8 = 1;
    PRINTF("u8  (expected:                    1): %10u, %10lu, %8x, %8lx\n", u8, u8, u8, u8);
    u8 = 255;
    PRINTF("u8  (expected:                  255): %10u, %10lu, %8x, %8lx\n", u8, u8, u8, u8);

    uint32_t u16;
    u16 = 1;
    PRINTF("u16 (expected:                    1): %10u, %10lu, %8x, %8lx\n", u16, u16, u16, u16);
    u16 = 65535;
    PRINTF("u16 (expected:                65535): %10u, %10lu, %8x, %8lx\n", u16, u16, u16, u16);


    uint32_t u32;
    u32 = 1;
    PRINTF("u32 (expected:                    1): %10u, %10lu, %8x, %8lx\n", u32, u32, u32, u32);
    u32 = 4294967295;
    PRINTF("u32 (expected:           4294967295): %10u, %10lu, %8x, %8lx\n", u32, u32, u32, u32);

    uint64_t u64;
    u64 = 1;
    PRINTF("u64 (expected:                    1): %20llu, %16llx\n", u64, u64);
    u64 = 18446744073709551615;
    PRINTF("u64 (expected: 18446744073709551615): %20llu, %16llx\n", u64, u64);

}
