#ifndef _TIMER_H_
#define _TIMER_H_



typedef enum {
    TIMER_0A = 0,
    TIMER_0B,
    TIMER_1A,
    TIMER_1B,
    TIMER_2A,
    TIMER_2B,
    TIMER_3A,
    TIMER_3B
} TIMER_TypeDef;



void HiResTimer_Init( void );
uint32_t HiResTimer_GetTick( void );
uint32_t HiResTimer_GetTimeUs( uint32_t TickStart, uint32_t TickEnd );

void Timer_Init( TIMER_TypeDef Timer, uint32_t MaxValue );
void Timer_Start( TIMER_TypeDef Timer );
void Timer_Stopp( TIMER_TypeDef Timer );
void Timer_SetMaxValue( TIMER_TypeDef Timer, uint32_t MaxValue );

void Timer_InitPwm( TIMER_TypeDef Timer, uint32_t MaxValue );
void Timer_SetPwmValue( TIMER_TypeDef Timer, uint32_t PwmValue );


void Timer_InitCapture( TIMER_TypeDef Timer );
uint32_t Timer_GetCaptureValue( TIMER_TypeDef Timer );

void Timer_EnableOverflowIrq( TIMER_TypeDef Timer );
void Timer_EnableCaptureIrq( TIMER_TypeDef Timer );
uint8_t Timer_GetOverflowFlag( TIMER_TypeDef Timer );
uint8_t Timer_GetCaptureFlag( TIMER_TypeDef Timer );
void Timer_ClearOverflowFlag( TIMER_TypeDef Timer );
void Timer_ClearCaptureFlag( TIMER_TypeDef Timer );


#endif
