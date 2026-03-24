#ifndef __FLASH_STORE_H
#define __FLASH_STORE_H

#include "stm32f10x.h"
#include "soft_rtc.h"

typedef struct
{
    u16 magic;
    u16 year;
    u16 month;
    u16 day;
    u16 hour;
    u16 minute;
    u16 second;
    s16 temp_x10;
    u16 humi_x10;
    u16 press_hpa_x10;
    u16 light_x10;
    u16 distance_x10;
    u16 flags;
    u16 fan_pwm;
    u16 reserve;
} FlashLogRecord;

#define FLASH_LOG_MAGIC 0xA55A

void FlashStore_Init(void);
u16  FlashStore_GetCount(void);
u8   FlashStore_Read(u16 index, FlashLogRecord *rec);
u8   FlashStore_Append(const FlashLogRecord *rec);
void  FlashStore_EraseAll(void);

#endif
