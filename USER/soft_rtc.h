#ifndef __SOFT_RTC_H
#define __SOFT_RTC_H

#include "stm32f10x.h"

typedef struct
{
    u16 year;
    u8  month;
    u8  day;
    u8  hour;
    u8  minute;
    u8  second;
} SoftRTC_Time;

void SoftRTC_Init(SoftRTC_Time *t);
void SoftRTC_Set(const SoftRTC_Time *t);
void SoftRTC_Get(SoftRTC_Time *t);
void SoftRTC_TickMs(u16 ms);

#endif
