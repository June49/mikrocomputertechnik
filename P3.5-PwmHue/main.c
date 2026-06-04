// P3.5-PwmHue
#include "microlib.h"

// Folgende Studierende haben den Versuch zusammen erstellt und abgegeben:
char Namen[] = "Veronica Ouethy";

uint16_t Adc_Read(uint8_t i); // Funktionsprototyp : Liest der ADC-Wert
void main(void) {
    uint16_t CWpoti; // CD vom Potentiometer
    uint32_t Pr;
    uint32_t Pg;
    uint32_t Pb;

    // Gegeben:
    uint16_t H;
    uint8_t S = 100;
    uint8_t V = 50;

    // Gesucht:
    uint8_t R, G, B;

    uint8_t hi,f,p,q,t; // Rechnung

    System_Init();
    Display_Init();
    Adc_Init();
           Pin_Init(3, PIN_ANALOG_IN); // ADC-Eingang (CH1)

        // Pin-Konfig/Init;
           Pin_Init(4, PIN_GPIO_OUT); // Signal A
           Pin_Init(5, PIN_GPIO_OUT); // Signal B
           Pin_Init(25, PIN_GPIO_OUT); // Signal C


           Pin_Init(9, PIN_TIMER_OUT); // Blau
           Pin_Init(10, PIN_TIMER_OUT); // Rot
           Pin_Init(11, PIN_TIMER_OUT); // Gruen


           Timer_InitPwm(TIMER_2B, 799999); // Timer 2B fuer 100 Hz, b
           Timer_InitPwm(TIMER_3A, 799999); // r
           Timer_InitPwm(TIMER_3B, 799999); // g

           Timer_Start(TIMER_2B); // Blau
           Timer_Start(TIMER_3A); // Rot
           Timer_Start(TIMER_3B); // Gruen


           while(1) {
               CWpoti = Adc_Read(1);
               Display_Printf(0, 0, "CWPoti %u", CWpoti); // Anzeige von CWPoti in der ersten Zeile

              H = (uint32_t)360 * CWpoti / 4095; //Berechnung von H(Farbton)
              Display_Printf(1,0, "H=%u", H);

              hi = H/60;
              f = H*100/60-(uint16_t)hi*100;
              p = (uint16_t)V*(100-(uint16_t)S)/100;
              q = (uint16_t)V*(100-(uint16_t)S*(uint16_t)f/100)/100;
              t = (uint16_t)V*(100-(uint16_t)S*(100-(uint16_t)f)/100)/100;

                   if( hi == 0 || hi == 6 ) {
                       R=V, G=t, B=p;
                   } else if(hi==1) {
                       R=q, G=V, B=p;
                   } else if(hi==2) {
                       R=p, G=V, B=t;
                   } else if(hi==3) {
                       R=p, G=q, B=V;
                   } else if(hi==4) {
                       R=t, G=p, B=V;
                   } else if(hi==5) {
                       R=V, G=p, B=q;
                   }
               Display_Printf(2, 0, R=%u G=%u B=%u", R, G, B);

               // Berechnun von PWM-Werte
               Pr = (uint32_t)800000 * R / 100;
               Pg = (uint32_t)800000 * G / 100;
               Pb = (uint32_t)800000 * B / 100;

               //Setzen von PWM fuer Rot, Gruen und Blau
               Timer_SetPwmValue(TIMER_3A, Pr);
               Timer_SetPwmValue(TIMER_3B, Pg);
               Timer_SetPwmValue(TIMER_2B, Pb);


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
