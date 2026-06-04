#include <stdint.h>
#include <string.h>
#include <driverlib/inc/hw_types.h>
#include <driverlib/prcm.h>
#include "microlib/inc/uart.h"
#include "microlib/inc/rtc.h"

static const uint8_t Rtc_DaysPerMonth[2][12] = {
                                                {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
                                                {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};





#define RTC_FIRST_DAY                  (1) /* monday was the day in 1.1.1900 */

static uint32_t Rtc_TimeZoneOffsetSeconds = 0;

uint32_t Rtc_GetSeconds( void ) {
    unsigned long Seconds;
    uint16_t MicroSeconds;
    PRCMRTCInUseSet();
    PRCMRTCGet( &Seconds, &MicroSeconds  );
    return Seconds;
}

void Rtc_SetSeconds( uint32_t Seconds ) {
    PRCMRTCInUseSet();
    PRCMRTCSet( Seconds, 0 );
}

void Rtc_SetTimeZone( uint16_t OffsetMinutes ) {
    Rtc_TimeZoneOffsetSeconds = OffsetMinutes*60;
}


static uint8_t Rtc_IsLeapYear( uint16_t Year ) {
    if(!((Year) % 4) && (((Year) % 100) || !((Year) % 400))) {
        return 1;
    }
    return 0;
}

static void Rtc_AdjustDaylightSaving( struct tm *TimeStruct ) {
    uint8_t hour, day, wday, month;

    TimeStruct->tm_isdst = 0;

    hour = TimeStruct->tm_hour;
    day = TimeStruct->tm_mday;  // tm_mday starts with 1
    wday = TimeStruct->tm_wday; // tm_wday starts with 0: Sunday
    month = TimeStruct->tm_mon+1;  // tm_mon starts with 0, month starts with 1

    // Check month:
    if( month < 3 || month > 10 ) {
        return; // Winter
    }

    if( day - wday >= 25 && (wday || hour >= 2) ){ // After last Sunday 2:00
        if( month == 10 ) {              // October -> Winter
            return; // Winter
        }
    } else {                    // Before last Sunday 2:00
        if( month == 3 ) {      // March -> Winter
            return; // Winter
        }
    }
    // Summertime:
    TimeStruct->tm_isdst = 1;
    hour++;                     // Add one hour
    if( hour == 24 ){           // Next day
        hour = 0;
        wday++;                 // Next weekday
        if( wday == 7 ) {
            wday = 0;
        }
        if( day == Rtc_DaysPerMonth[Rtc_IsLeapYear(TimeStruct->tm_year+RTC_BASE_YEAR)][month-1] ) {       // Next month
            day = 0;
            month++;
        }
        day++;
    }
    TimeStruct->tm_hour = hour;
    TimeStruct->tm_mday = day;
    TimeStruct->tm_wday = wday;
}

int32_t Rtc_GetLocalTime(uint32_t TimeSeconds, struct tm *TimeStruct) {
    uint32_t CurrTime;
    uint32_t YearDay;
    uint32_t Year;
    uint16_t DaysPerYear;
    uint8_t IsLeapYear = 0;

    if( TimeStruct == NULL ) {
        return 1; // Error
    }
    // convert timer from GMT to local
    TimeSeconds += Rtc_TimeZoneOffsetSeconds;

    /* break down TimeSeconds to time and date */
    CurrTime = TimeSeconds % (24*3600);
    YearDay = TimeSeconds / (24*3600);

    TimeStruct->tm_hour = CurrTime / 3600;
    TimeStruct->tm_min = (CurrTime % 3600) / 60;
    TimeStruct->tm_sec = CurrTime % 60;
    TimeStruct->tm_wday = (YearDay + RTC_FIRST_DAY) % 7;

    Year = RTC_BASE_YEAR;
    while( 1 ) {
        DaysPerYear = 365;
        if( Rtc_IsLeapYear(Year) ) {
            DaysPerYear ++;
        }
        if( YearDay < DaysPerYear ) {
            break;
        }
        YearDay -= DaysPerYear;
        Year ++;
    }

    TimeStruct->tm_year = Year - RTC_BASE_YEAR;
    TimeStruct->tm_yday = YearDay;

    IsLeapYear = Rtc_IsLeapYear(Year);
    for (TimeStruct->tm_mon = 0; (YearDay >= Rtc_DaysPerMonth[IsLeapYear][TimeStruct->tm_mon]); TimeStruct->tm_mon++) {
        YearDay -= Rtc_DaysPerMonth[IsLeapYear][TimeStruct->tm_mon];
    }
    TimeStruct->tm_mday = YearDay + 1;

    Rtc_AdjustDaylightSaving(TimeStruct);

    return 0;
}

void Rtc_MakeTime( uint32_t *TimeSeconds, struct tm *TimeStruct ) {
    uint16_t Year;
    uint8_t Month;
    uint16_t DaysPerYear;
    *TimeSeconds = 0;
    for(Year=RTC_BASE_YEAR;Year<TimeStruct->tm_year+RTC_BASE_YEAR;Year++) {
        DaysPerYear = 365;
        if( Rtc_IsLeapYear(Year) ) {
            DaysPerYear ++;
        }
        *TimeSeconds += DaysPerYear*24*60*60;
    }
    for(Month=0;Month<TimeStruct->tm_mon;Month++) {
        *TimeSeconds += Rtc_DaysPerMonth[Rtc_IsLeapYear(Year)][Month]*24*60*60;
    }
    *TimeSeconds += (TimeStruct->tm_mday-1)*24*60*60;
    *TimeSeconds += TimeStruct->tm_hour*60*60;
    *TimeSeconds += TimeStruct->tm_min*60;
    *TimeSeconds += TimeStruct->tm_sec;
}

/*
void Rtc_Test( void ) {

    uint32_t TimeSeconds = 0;
    uint8_t h;
    struct tm TimeStruct;

    PRINTF("Test summer time:\n");
    TimeStruct.tm_year = 2018-RTC_BASE_YEAR;
    TimeStruct.tm_mon = 3-1;
    TimeStruct.tm_mday = 25;
    TimeStruct.tm_hour = 0;
    TimeStruct.tm_min = 0;
    TimeStruct.tm_sec = 0;
    Rtc_MakeTime(&TimeSeconds,&TimeStruct);
    for(h=0;h<5;h++){
        Rtc_GetLocalTime(TimeSeconds, &TimeStruct);
        PRINTF("%d:%02d:%02d %02d.%02d.%04d --> ",
                TimeStruct.tm_hour, TimeStruct.tm_min, TimeStruct.tm_sec,
                TimeStruct.tm_mday, TimeStruct.tm_mon+1, TimeStruct.tm_year+RTC_BASE_YEAR );
        Rtc_AdjustDaylightSaving(&TimeStruct);
        PRINTF("%d:%02d:%02d %02d.%02d.%04d\n",
                TimeStruct.tm_hour, TimeStruct.tm_min, TimeStruct.tm_sec,
                TimeStruct.tm_mday, TimeStruct.tm_mon+1, TimeStruct.tm_year+RTC_BASE_YEAR );
        TimeSeconds += 60*60;
    }

    PRINTF("Test winter time:\n");
    TimeStruct.tm_mon = 10-1;
    TimeStruct.tm_mday = 28;
    TimeStruct.tm_hour = 0;
    Rtc_MakeTime(&TimeSeconds,&TimeStruct);
    for(h=0;h<5;h++){
        Rtc_GetLocalTime(TimeSeconds, &TimeStruct);
        PRINTF("%d:%02d:%02d %02d.%02d.%04d --> ",
                TimeStruct.tm_hour, TimeStruct.tm_min, TimeStruct.tm_sec,
                TimeStruct.tm_mday, TimeStruct.tm_mon+1, TimeStruct.tm_year+RTC_BASE_YEAR );
        Rtc_AdjustDaylightSaving(&TimeStruct);
        PRINTF("%d:%02d:%02d %02d.%02d.%04d\n",
                TimeStruct.tm_hour, TimeStruct.tm_min, TimeStruct.tm_sec,
                TimeStruct.tm_mday, TimeStruct.tm_mon+1, TimeStruct.tm_year+RTC_BASE_YEAR );

        TimeSeconds += 60*60;
    }
}
*/
