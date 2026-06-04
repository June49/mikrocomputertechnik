// P3.3-TimerInterrupt
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

void Blink(void);
void WechselD1(void);
void Timer_Isr(void);
void main(void) {

    uint16_t i = 0;
    System_Init();


          Pin_Init(26, PIN_GPIO_OUT); // LED D1
          Pin_Init(27, PIN_GPIO_OUT); // LED D2

          Timer_Init(TIMER_2A, 17999999); // Timer 2A fuer 225 ms

          Isr_Register(IRQ_TIMER_2A, Timer_Isr);
          Timer_EnableOverflowIrq(TIMER_2A);
          Isr_EnableAll();

          Timer_Start(TIMER_2A);



           while(1) {
               // laeuft staendig
               DelayMs(116);

               Display_Printf(0,0, "%u %u", i, i/8);
               Display_Update();

               i++;

               WechselD1();
}

}

void Blink(void){

    Pin_ToggleOutput(27);
}

void WechselD1(void){

    Pin_ToggleOutput(26);
}

void Timer_Isr(void){ // Warten bis Ueberlauf

               Blink(); // D2 umschalten

               Timer_ClearOverflowFlag(TIMER_2A); // loescht das Overflow-Flag

               }
