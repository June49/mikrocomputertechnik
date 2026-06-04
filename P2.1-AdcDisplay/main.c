// P2.1-AdcDisplay
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

uint16_t Adc_Read(uint8_t i); // Funktionsprototyp : Liest der ADC-Wert
void main(void) {
    uint16_t CWPoti; // CD vom Potentiometer
    uint16_t UPoti; // Spannung des Potentiometers in mv
    uint16_t CWTemp; // CD vom Temperatursensor
    int16_t T; // Temperatur in Hundertstel  °C

    System_Init();
    Display_Init();
    Adc_Init();
           Pin_Init(3, PIN_ANALOG_IN); // ADC-Eingang (CH1)

        // Pin-Konfig/Init;
           Pin_Init(4, PIN_GPIO_OUT); // Signal A
           Pin_Init(5, PIN_GPIO_OUT); // Signal B
           Pin_Init(25, PIN_GPIO_OUT); // Signal C
           // RGB-LED des ADC-MUX

           Pin_Init(10, PIN_GPIO_OUT); // Rot
           Pin_Init(11, PIN_GPIO_OUT); // Gruen
           Pin_Init(9, PIN_GPIO_OUT); // Blau



           while(1) {
               CWPoti = Adc_Read(1);
               Display_Printf(0, 0, "CWPoti %d", CWPoti); // Anzeige von CWPoti in der ersten Zeile

               UPoti = (uint32_t) CWPoti * 3256 / 4096 ;  //  Berechnung von der Spannung UPoti
               Display_Printf(1, 0, "UPoti %d mV", UPoti); // Anzeige von der Spannung in der zweiten Zeile

               Display_Printf(2, 0, "UPoti %d.%03d V", UPoti / 1000, UPoti % 1000); // Anzeige von UPoti Vor dem Komma und nach dem Komma

               CWTemp = Adc_Read(5);
               Display_Printf(3, 0, "CWTemp %d", CWTemp); // Anzeige von CWTemp in der vierten Zeile

               T = ((int32_t)4077 * CWTemp - 2051282) / 1000; // Berechnung von der Temperatur
               Display_Printf(4, 0, "Temp %d hC", T); // Anzeige von der Temperatur in der fuenften Zeile

               Display_Printf(5, 0, "Temp %d.%02d C", T / 100, T % 100); // Anzeige von der Temperatur in der sechsten Zeile


               if(CWPoti <= 1347){
                   Pin_SetOutputHigh(10); // Rot an
                   Pin_SetOutputLow(11); //Gruen aus
                   Pin_SetOutputLow(9); // Blau aus
               }
               else if(CWPoti >= 1348 && CWPoti <= 2696){
                   Pin_SetOutputLow(10); // Rot aus
                   Pin_SetOutputHigh(11); // Gruen an
                   Pin_SetOutputLow(9); // Blau aus
               }
               else {
                   Pin_SetOutputLow(10); // Rot aus
                   Pin_SetOutputLow(11); // Gruen aus
                   Pin_SetOutputHigh(9); // Blau an
               }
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
