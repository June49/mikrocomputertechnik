// P3.4-PwmSingle
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

uint16_t Adc_Read(uint8_t i); // Funktionsprototyp : Liest der ADC-Wert
void main(void) {
    uint16_t CWPoti; // CD vom Potentiometer
    uint32_t P;

    System_Init();
    Display_Init();
    Adc_Init();
           Pin_Init(3, PIN_ANALOG_IN); // ADC-Eingang (CH1)

        // Pin-Konfig/Init;
           Pin_Init(4, PIN_GPIO_OUT); // Signal A
           Pin_Init(5, PIN_GPIO_OUT); // Signal B
           Pin_Init(25, PIN_GPIO_OUT); // Signal C


           Pin_Init(11, PIN_TIMER_OUT); // Gruen


           Timer_InitPwm(TIMER_3B, 15999999); // Timer 3B fuer 5 Hz
           //Timer_InitPwm(TIMER_3B, 799999); // Timer 3B fuer 100 Hz
           Timer_Start(TIMER_3B);


           while(1) {

               Display_Clear();
               CWPoti = Adc_Read(1);
               Display_Printf(0, 0, "CWPoti %u", CWPoti); // Anzeige von CWPoti in der ersten Zeile

               P = (uint32_t)16000000 * CWPoti / 4095 ;  //  Berechnung von P fuer 5 Hz
               //P = (uint32_t)800000 * CWPoti / 4095; // Berechnung von P fuer 100 Hz
               Display_Printf(1, 0, "P %u", P); // Anzeige von der Spannung in der zweiten Zeile

               Timer_SetPwmValue(TIMER_3B, P);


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
