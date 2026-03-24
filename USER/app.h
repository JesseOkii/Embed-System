#ifndef __APP_H
#define __APP_H

#include "stm32f10x.h"
#include "soft_rtc.h"
#include "flash_store.h"

typedef enum
{
    PAGE_OVERVIEW = 0,
    PAGE_SETTINGS,
    PAGE_LOGS
} AppPage;

typedef struct
{
    s16 temp_x10;
    u16 humi_x10;
    u32 press_pa;
    u16 light_x10;
    u16 distance_x10;
    u8  heater_on;
    u8  lamp_on;
    u8  fan_pwm;
    u8  alarm_on;
    u8  auto_mode;
    u8  security_armed;
    s16 temp_set_x10;
    u16 light_set_x10;
    s16 temp_high_alarm_x10;
    s16 temp_low_alarm_x10;
    u16 security_delta_x10;
    u16 log_interval_sec;
    u16 security_base_x10;
    AppPage page;
    u8  edit_index;
    SoftRTC_Time now;
    u16 log_view_index;
    u16 log_count;
} AppState;

void App_Init(void);
void App_Tick20ms(void);
void App_SampleSensors(void);
void App_UpdateControl(void);
void App_HandleKey(u8 key);
void App_PeriodicLog(void);
void App_RS485Report(void);
AppState *App_GetState(void);
u8 App_GetLogRecord(u16 index, FlashLogRecord *rec);

#endif
