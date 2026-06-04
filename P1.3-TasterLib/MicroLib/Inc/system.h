#ifndef _SYSTEM_H_
#define _SYSTEM_H_
#define CPU_CLOCK_HZ            ((uint32_t) 80000000)
#define CPU_CLOCK_MHZ           ((uint32_t) 80)

#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_ints.h"

#define IRQ_TIMER_0A  INT_TIMERA0A
#define IRQ_TIMER_0B  INT_TIMERA0B
#define IRQ_TIMER_1A  INT_TIMERA1A
#define IRQ_TIMER_1B  INT_TIMERA1B
#define IRQ_TIMER_2A  INT_TIMERA2A
#define IRQ_TIMER_2B  INT_TIMERA2B
#define IRQ_TIMER_3A  INT_TIMERA3A
#define IRQ_TIMER_3B  INT_TIMERA3B

#define IRQ_UART_0    INT_UARTA0
#define IRQ_UART_1    INT_UARTA1

uint32_t GetTick( void );
void System_Init( void );
void Isr_Register( uint32_t IrqNum, void (*Isr)(void) );
void Isr_EnableAll( void );
void Isr_EnableAllNested( uint8_t EnablePrev );
uint8_t Isr_DisableAll( void );
#endif
