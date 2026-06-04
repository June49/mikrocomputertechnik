#ifndef _DELAY_H_
#define _DELAY_H_
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#define DelayUs(x)           (ROM_UtilsDelayDirect(x*80/3))
#define DelayMs(x)           (DelayUs(x*1000))

#endif
