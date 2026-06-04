#ifndef _RTC_H_
#define _RTC_H_
#include <time.h>

#define RTC_BASE_YEAR                  (1900)

void Rtc_AddSntpServer( const char *Name );
void Rtc_PrintSntpServers( void );
int32_t Rtc_GetSntp( void );
void Rtc_SetSeconds( uint32_t Seconds );
uint32_t Rtc_GetSeconds( void );
void Rtc_SetTimeZone( uint16_t OffsetMinutes );
int32_t Rtc_GetLocalTime(uint32_t TimeSeconds, struct tm *LocalTime);
void Rtc_Test( void );

#endif
