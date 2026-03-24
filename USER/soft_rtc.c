#include "soft_rtc.h"

static SoftRTC_Time g_rtc;
static u16 g_ms_acc = 0;

static u8 SoftRTC_IsLeapYear(u16 year)
{
    if((year % 400) == 0) return 1;
    if((year % 100) == 0) return 0;
    if((year % 4) == 0)   return 1;
    return 0;
}

static u8 SoftRTC_GetMonthDays(u16 year, u8 month)
{
    static const u8 days_table[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    u8 days = days_table[month - 1];
    if(month == 2 && SoftRTC_IsLeapYear(year))
    {
        days = 29;
    }
    return days;
}

static void SoftRTC_Normalize(void)
{
    while(g_rtc.second >= 60)
    {
        g_rtc.second -= 60;
        g_rtc.minute++;
    }

    while(g_rtc.minute >= 60)
    {
        g_rtc.minute -= 60;
        g_rtc.hour++;
    }

    while(g_rtc.hour >= 24)
    {
        g_rtc.hour -= 24;
        g_rtc.day++;
    }

    while(g_rtc.month < 1) g_rtc.month = 1;
    while(g_rtc.month > 12)
    {
        g_rtc.month -= 12;
        g_rtc.year++;
    }

    while(g_rtc.day > SoftRTC_GetMonthDays(g_rtc.year, g_rtc.month))
    {
        g_rtc.day -= SoftRTC_GetMonthDays(g_rtc.year, g_rtc.month);
        g_rtc.month++;
        if(g_rtc.month > 12)
        {
            g_rtc.month = 1;
            g_rtc.year++;
        }
    }

    if(g_rtc.day == 0)
    {
        g_rtc.day = 1;
    }
}

void SoftRTC_Init(SoftRTC_Time *t)
{
    if(t != 0)
    {
        g_rtc = *t;
    }
    else
    {
        g_rtc.year   = 2026;
        g_rtc.month  = 3;
        g_rtc.day    = 24;
        g_rtc.hour   = 12;
        g_rtc.minute = 0;
        g_rtc.second = 0;
    }
    g_ms_acc = 0;
    SoftRTC_Normalize();
}

void SoftRTC_Set(const SoftRTC_Time *t)
{
    if(t == 0) return;
    g_rtc = *t;
    SoftRTC_Normalize();
}

void SoftRTC_Get(SoftRTC_Time *t)
{
    if(t == 0) return;
    *t = g_rtc;
}

void SoftRTC_TickMs(u16 ms)
{
    g_ms_acc += ms;
    while(g_ms_acc >= 1000)
    {
        g_ms_acc -= 1000;
        g_rtc.second++;
        SoftRTC_Normalize();
    }
}
