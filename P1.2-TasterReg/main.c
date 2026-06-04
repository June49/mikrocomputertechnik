// P1-BlinkReg
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

void main(void) {
    uint16_t zneu;
    uint16_t zalt;
    System_Init();
    PIN_CONFIG_9 = 32; // Pin 9, Port A1, Bit 1,  blau
    PIN_CONFIG_11 = 32; // Pin 11, Port A1, Bit 3,  gruen
    PIN_CONFIG_10 = 32; // Pin 10, Port A1, Bit 2,    rot
    PIN_CONFIG_30 = 32;
    PIN_CONFIG_6 = 0; // Taster B1, Pin 6, Port A0, Bit 6,  blau
    PIN_CONFIG_7 = 0; // Taster B2, Pin 7, Port A0, Bit 7,    gruen
    PIN_CONFIG_17 = 0; // Taster B3, Pin 17, Port A2, Bit 1,    rot
    GPIO_DIR_A3 |= (1<<6); // Pin A3.6 als Ausgang fuer D3
    GPIO_DIR_A1 |= (1<<1); // Pin A1.1 als Ausgang fuer die blaue RGB-LED,  blau
    GPIO_DIR_A1 |= (1<<3); // Pin A1.3 als  fuer die gruene RGB-LED,          gruen
    GPIO_DIR_A1 |= (1<<2); // Pin A1.2 als Aisgang fuer die rote RGB-LED,        rot

        while(1) {
             if((GPIO_DATA_A0 & (1<<6))  != 0){ // falls Taster B1 gedrueckt
                 GPIO_DATA_A1 |= 1<<1; // blaue RGB-LED an
             }else{ //ansonsten
                 GPIO_DATA_A1 &= ~(1<<1); //  blaue RGB-LED aus
             }
             if((GPIO_DATA_A0 & (1 << 7)) != 0){ // falls Taster B2 gedrueckt
                 GPIO_DATA_A1 |= 1<<3; //gruene RGB-LED an
             }else{ // ansonsten
                GPIO_DATA_A1 &= ~(1<<3); // gruene RGB-LED aus
             }
            if((GPIO_DATA_A2 & (1<<1)) != 0){ // falls Taster B3 gedrueckt
                 GPIO_DATA_A1 |= 1<<2; // rote RGB-LED an
             }else{         // ansonten
                GPIO_DATA_A1 &= ~(1<<2); //rote RGB-LED aus
             }

             if((GPIO_DATA_A2 &(1<<1)) != 0){ // falls Taster B3 gedrueckt
                 zneu = 1;
             }else{
                 zneu = 0;
             }
             if((zneu == 1) && (zalt == 0)){
                 GPIO_DATA_A3 ^= (1 << 6);  //   Zustand wechseln
                 zalt = zneu;
             }

             zalt = zneu;

    }
}
