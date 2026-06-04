// P2.1-AdcDisplay
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

uint16_t Adc_Read(uint8_t i); // Funktionsprototyp : Liest der ADC-Wert
void main(void) {

    uint16_t CWx; // Codewort Joystick x-Richtung
    uint16_t CWy; // Codeword Joystick y-Richtung

    int16_t x; // x-Position auf Diyplay
    int16_t y; // y-Position auf Display

   // erhaltene Werte nach Ablesen auf dem Display
    int16_t Mx = 1882 ;
    int16_t My = 1961;

    System_Init();
    Display_Init();
    Adc_Init();
           Pin_Init(3, PIN_ANALOG_IN); // ADC-Eingang (CH1)

        // Pin-Konfig/Init;
           Pin_Init(4, PIN_GPIO_OUT); // Signal A
           Pin_Init(5, PIN_GPIO_OUT); // Signal B
           Pin_Init(25, PIN_GPIO_OUT); // Signal C
           // RGB-LED des ADC-MUX


           while(1) {
               CWx = Adc_Read(0); //Joystick x-Richtung
               CWy = Adc_Read(3); // Joystick y-Richtung

               x = (CWx - Mx) * 50 / 2200 + 50;
               y = (CWy - My) * 31 / 2200 + 31;

               if(x < 4){
                   x = 4;
               }
               else if(x > (101 - 4)){
                   x = 101 - 4 ;
               }
               if(y < 4){
                   y = 4;
               }
               else if(y > (63 - 4)){
                   y = 63 - 4;
               }
               Display_Clear();
               Display_Printf(0, 0, "Joy %d %d", CWx, CWy);
               Display_FillCircle(x, y, 4,1);
               Display_Update();
}

}
uint16_t Adc_Read(uint8_t i){
    if (i == 0){
        Pin_SetOutputLow(4); // A = 0
        Pin_SetOutputLow(5); // B = 0
        Pin_SetOutputLow(25); // C = 0
    }
    else if(i == 1){
        Pin_SetOutputHigh(4); // A = 1
        Pin_SetOutputLow(5); // B = 0
        Pin_SetOutputLow(25); // 0
    }
    else if(i == 3){
        Pin_SetOutputHigh(4); // A = 1
        Pin_SetOutputHigh(5); // B = 1
        Pin_SetOutputLow(25); // C = 0
    }
    else if(i == 5){
        Pin_SetOutputHigh(4); // A = 1
        Pin_SetOutputLow(5); // B = 0
        Pin_SetOutputHigh(25); // C = 1
    }
    DelayUs(100); // 100 Us warten
    return Adc_GetResult(ADC_CH1); // Rueckgabe  von CD

}

