// P3.2-TimerPolling
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

void Blink(void);
void main(void) {

    System_Init();
    Pin_Init(6, PIN_GPIO_IN); //Taster B1

           Pin_Init(11, PIN_GPIO_OUT); // Gruene RGB-LED


          Pin_Init(27, PIN_GPIO_OUT); // LED D2
          Timer_Init(TIMER_2A, 17999999); // Timer 2A fuer 225 ms
          Timer_Start(TIMER_2A);



           while(1) {
               if(Pin_GetInput(6) == 1){  // falls Taster B1 gedrueckt
                   Pin_SetOutputHigh(11); // gruene LED an
               }else{
                   Pin_SetOutputLow(11); // gruene LED aus
               }

               if(Timer_GetOverflowFlag(TIMER_2A) == 1){ // Warten bis Ueberlauf

               Blink();

               Timer_ClearOverflowFlag(TIMER_2A);
               }
}

}
void Blink(void)
{
   Pin_ToggleOutput(27); // Wechseln vom Zustand

}
