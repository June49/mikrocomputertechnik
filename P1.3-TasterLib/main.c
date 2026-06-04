// P1.3-TasterLib
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

void main(void) {
    System_Init();
    uint16_t zneu;
    uint16_t zalt;
        // Pin-Konfig/Init;
           Pin_Init(6, PIN_GPIO_IN); //Taster B1
           Pin_Init(7, PIN_GPIO_IN); // Taster B2
           Pin_Init(17, PIN_GPIO_IN); // Taster B3
           Pin_Init(30, PIN_GPIO_OUT); // LED D3
           Pin_Init(9, PIN_GPIO_OUT); // blaue RGB_LED
           Pin_Init(11, PIN_GPIO_OUT); // gruene RGB_LED
           Pin_Init(10, PIN_GPIO_OUT); // rote RGB_LED

           while(1) {
                if(Pin_GetInput(6) == 1){ // falls Taster B1 gedrueckt
                    Pin_SetOutputHigh(9); // blaue LED an
                }else{
                    Pin_SetOutputLow(9); // blauevLED aus
                }
                if(Pin_GetInput(7) == 1){ // falls Taster B2 gedrueckt
                    Pin_SetOutputHigh(11); // gruene LED an
                }else{
                    Pin_SetOutputLow(11); // gruene LED aus
                }
                if(Pin_GetInput(17) == 1){ // falls Taster B3 gedrueckt
                    Pin_SetOutputHigh(10); // rote LED an
                }else{
                    Pin_SetOutputLow(10); // rote LED aus
                }
                // Anforderung 2: LED 30 wechselt Zustand bei Tastendruck (Flanke)
                if(Pin_GetInput (17) == 1){ // falls Taster B3 gedrueckt
                                Pin_SetOutputHigh(10); // rote RGB-LED an
                            }else{         // ansonten
                               Pin_SetOutputLow(10); //rote RGB-LED aus
                            }

                            if(Pin_GetInput(17) == 1){ // falls Taster B3 gedrueckt
                                zneu = 1;
                            }else{
                                zneu = 0;
                            }
                            if((zneu == 1) && (zalt == 0)){
                                Pin_ToggleOutput(6);  //   Zustand wechseln
                                zalt = zneu;
                            }

                            zalt = zneu;
           }
}
