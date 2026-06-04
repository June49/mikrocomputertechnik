// P1-BlinkReg
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

void main(void) {
    System_Init();
    PIN_CONFIG_30 = 32; // initialisierung von Pin
    GPIO_DIR_A3 |= (1 << 6);
    while(1) {

        //aktivierung von LED_D3

        GPIO_DATA_A3 |= (1 << 6);

        // Delay in ms

        DelayMs(250);


       //Deaktivieren von LED_D3

        GPIO_DATA_A3 &= ~(1<<6);

        // Delay in ms

        DelayMs(250);

     }

}
