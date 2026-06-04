#ifndef _POWER_H_
#define _POWER_H_
void Power_ClockEnable( uint32_t PeripheralBase );
void Power_ClockDisable( uint32_t PeripheralBase );
uint32_t Power_ClockGet( uint32_t PeripheralBase );
uint32_t Power_Reset( uint32_t PeripheralBase );
#endif
