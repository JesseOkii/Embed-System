#include "app.h"
#include "ds18b20.h"
#include "dht11.h"
#include "bmp280.h"
#include "light.h"
#include "beep.h"
#include "hcsr04.h"
#include "fan.h"
#include "rs485.h"
#include "key.h"
#include "led.h"
#include <stdio.h>
#include <stdlib.h>

static AppState g_app;
static u16 g_beep_ms = 0;
static u8  g_beep_phase = 0;

static void App_OutputsApply(void)
{
    LED0 = g_app.heater_on ? 0 : 1;
    LED1 = g_app.lamp_on   ? 0 : 1;
    FAN_SetDuty(g_app.fan_pwm);
}

static void App_UpdateAlarmAndSecurity(void)
{
    u8 temp_alarm = 0;
    u8 security_alarm = 0;
    s32 diff;

    if(g_app.temp_x10 > g_app.temp_high_alarm_x10 || g_app.temp_x10 < g_app.temp_low_alarm_x10)
    {
        temp_alarm = 1;
    }

    if(g_app.security_armed && g_app.distance_x10 > 0)
    {
        diff = (s32)g_app.distance_x10 - (s32)g_app.security_base_x10;
        if(diff < 0) diff = -diff;
        if((u16)diff > g_app.security_delta_x10)
        {
            security_alarm = 1;
        }
    }

    g_app.alarm_on = (temp_alarm || security_alarm) ? 1 : 0;
}

static u8 App_MapFanDutyByTemp(void)
{
    s16 d = g_app.temp_x10 - g_app.temp_set_x10;
    if(d <= 0) return 0;
    if(d >= 80) return 100;
    return (u8)((d * 100) / 80);
}

static void App_CreateLogRecord(FlashLogRecord *rec)
{
    rec->magic          = FLASH_LOG_MAGIC;
    rec->year           = g_app.now.year;
    rec->month          = g_app.now.month;
    rec->day            = g_app.now.day;
    rec->hour           = g_app.now.hour;
    rec->minute         = g_app.now.minute;
    rec->second         = g_app.now.second;
    rec->temp_x10       = g_app.temp_x10;
    rec->humi_x10       = g_app.humi_x10;
    rec->press_hpa_x10  = (u16)((g_app.press_pa * 10UL) / 100UL);
    rec->light_x10      = g_app.light_x10;
    rec->distance_x10   = g_app.distance_x10;
    rec->flags          = 0;
    if(g_app.heater_on) rec->flags |= 0x0001;
    if(g_app.lamp_on)   rec->flags |= 0x0002;
    if(g_app.alarm_on)  rec->flags |= 0x0004;
    if(g_app.auto_mode) rec->flags |= 0x0008;
    if(g_app.security_armed) rec->flags |= 0x0010;
    rec->fan_pwm        = g_app.fan_pwm;
    rec->reserve        = 0;
}

void App_Init(void)
{
    SoftRTC_Time start_time;

    start_time.year   = 2026;
    start_time.month  = 3;
    start_time.day    = 24;
    start_time.hour   = 12;
    start_time.minute = 0;
    start_time.second = 0;

    SoftRTC_Init(&start_time);

    DS18B20_Init();
    DHT11_Init();
    LIGHT_Init();
    BMP280_Init();
    HCSR04_Init();
    BEEP_Init();
    FAN_Init();
    RS485_Init(115200);
    KEY_Init();
    LED_Init();
    FlashStore_Init();

    g_app.temp_set_x10         = 260;
    g_app.light_set_x10        = 600;
    g_app.temp_high_alarm_x10  = 320;
    g_app.temp_low_alarm_x10   = 150;
    g_app.security_delta_x10   = 150;
    g_app.log_interval_sec     = 10;
    g_app.auto_mode            = 1;
    g_app.page                 = PAGE_OVERVIEW;
    g_app.edit_index           = 0;
    g_app.log_view_index       = 0;
    g_app.security_armed       = 0;
    g_app.heater_on            = 0;
    g_app.lamp_on              = 0;
    g_app.fan_pwm              = 0;

    LED0 = 1;
    LED1 = 1;
    BEEP_Off();

    App_SampleSensors();
    if(g_app.distance_x10 > 0)
    {
        g_app.security_base_x10 = g_app.distance_x10;
        g_app.security_armed = 1;
    }
    g_app.log_count = FlashStore_GetCount();
}

void App_Tick20ms(void)
{
    SoftRTC_TickMs(20);
    SoftRTC_Get(&g_app.now);

    if(g_app.alarm_on)
    {
        g_beep_ms += 20;
        if(g_beep_ms >= 300)
        {
            g_beep_ms = 0;
            g_beep_phase = !g_beep_phase;
            if(g_beep_phase)
            {
                BEEP_SetFreq(2200);
                BEEP_On();
            }
            else
            {
                BEEP_Off();
            }
        }
    }
    else
    {
        g_beep_ms = 0;
        g_beep_phase = 0;
        BEEP_Off();
    }
}

void App_SampleSensors(void)
{
    s16 t_x10;
    u8 humi_i, humi_d, temp_i, temp_d;
    s32 bmp_t_x100;
    u32 press_pa;
    u16 dist_x10;

    if(DS18B20_ReadTemperature_x10(&t_x10) == 0)
    {
        g_app.temp_x10 = t_x10;
    }

    if(DHT11_Read(&humi_i, &humi_d, &temp_i, &temp_d) == 0)
    {
        g_app.humi_x10 = (u16)humi_i * 10 + humi_d;
    }

    if(BMP280_ReadTemperaturePressure(&bmp_t_x100, &press_pa) == 0)
    {
        g_app.press_pa = press_pa;
    }

    g_app.light_x10 = LIGHT_ReadPercent_x10();

    if(HCSR04_ReadDistance_x10(&dist_x10) == 0)
    {
        g_app.distance_x10 = dist_x10;
        if(!g_app.security_armed)
        {
            g_app.security_base_x10 = dist_x10;
            g_app.security_armed = 1;
        }
    }

    App_UpdateAlarmAndSecurity();
}

void App_UpdateControl(void)
{
    if(g_app.auto_mode)
    {
        if(g_app.temp_x10 < (g_app.temp_set_x10 - 5)) g_app.heater_on = 1;
        else if(g_app.temp_x10 > (g_app.temp_set_x10 + 3)) g_app.heater_on = 0;

        if(g_app.light_x10 < (g_app.light_set_x10 - 30)) g_app.lamp_on = 1;
        else if(g_app.light_x10 > (g_app.light_set_x10 + 20)) g_app.lamp_on = 0;

        g_app.fan_pwm = App_MapFanDutyByTemp();
    }
    App_OutputsApply();
    App_UpdateAlarmAndSecurity();
}

void App_HandleKey(u8 key)
{
    switch(key)
    {
        case KEY0_PRES:
            g_app.page = (AppPage)(((u8)g_app.page + 1) % 3);
            if(g_app.page == PAGE_SETTINGS) g_app.edit_index = 0;
            break;

        case KEY1_PRES:
            if(g_app.page == PAGE_OVERVIEW)
            {
                g_app.auto_mode = !g_app.auto_mode;
                if(!g_app.auto_mode)
                {
                    g_app.heater_on = 0;
                    g_app.lamp_on = 0;
                    g_app.fan_pwm = 0;
                }
            }
            else if(g_app.page == PAGE_SETTINGS)
            {
                g_app.edit_index++;
                if(g_app.edit_index > 5) g_app.edit_index = 0;
            }
            else if(g_app.page == PAGE_LOGS)
            {
                if(g_app.log_view_index > 0) g_app.log_view_index--;
            }
            break;

        case WKUP_PRES:
            if(g_app.page == PAGE_OVERVIEW)
            {
                g_app.alarm_on = 0;
                g_app.security_base_x10 = g_app.distance_x10;
                g_app.security_armed = 1;
            }
            else if(g_app.page == PAGE_SETTINGS)
            {
                switch(g_app.edit_index)
                {
                    case 0:
                        g_app.temp_set_x10 += 5;
                        if(g_app.temp_set_x10 > 350) g_app.temp_set_x10 = 180;
                        break;
                    case 1:
                        g_app.light_set_x10 += 50;
                        if(g_app.light_set_x10 > 1000) g_app.light_set_x10 = 200;
                        break;
                    case 2:
                        g_app.temp_high_alarm_x10 += 5;
                        if(g_app.temp_high_alarm_x10 > 400) g_app.temp_high_alarm_x10 = 250;
                        break;
                    case 3:
                        g_app.temp_low_alarm_x10 += 5;
                        if(g_app.temp_low_alarm_x10 > 250) g_app.temp_low_alarm_x10 = 50;
                        break;
                    case 4:
                        g_app.security_delta_x10 += 20;
                        if(g_app.security_delta_x10 > 500) g_app.security_delta_x10 = 80;
                        break;
                    case 5:
                        g_app.log_interval_sec += 5;
                        if(g_app.log_interval_sec > 60) g_app.log_interval_sec = 5;
                        break;
                    default:
                        break;
                }
            }
            else if(g_app.page == PAGE_LOGS)
            {
                if(g_app.log_count > 0 && g_app.log_view_index + 1 < g_app.log_count)
                {
                    g_app.log_view_index++;
                }
            }
            break;

        default:
            break;
    }

    App_UpdateControl();
}

void App_PeriodicLog(void)
{
    FlashLogRecord rec;
    App_CreateLogRecord(&rec);
    FlashStore_Append(&rec);
    g_app.log_count = FlashStore_GetCount();
    if(g_app.log_count > 0)
    {
        g_app.log_view_index = g_app.log_count - 1;
    }
}

void App_RS485Report(void)
{
    char buf[160];
    int temp_frac = g_app.temp_x10 >= 0 ? (g_app.temp_x10 % 10) : -(g_app.temp_x10 % 10);

    sprintf(buf,
            "TIME=%04d-%02d-%02d %02d:%02d:%02d,T=%d.%dC,H=%d.%d%%,P=%d.%dhPa,L=%d.%d%%,D=%d.%dcm,HEAT=%d,LAMP=%d,FAN=%d,ALM=%d\r\n",
            g_app.now.year,
            g_app.now.month,
            g_app.now.day,
            g_app.now.hour,
            g_app.now.minute,
            g_app.now.second,
            g_app.temp_x10 / 10, temp_frac,
            g_app.humi_x10 / 10, g_app.humi_x10 % 10,
            (int)(g_app.press_pa / 100), (int)((g_app.press_pa % 100) / 10),
            g_app.light_x10 / 10, g_app.light_x10 % 10,
            g_app.distance_x10 / 10, g_app.distance_x10 % 10,
            g_app.heater_on,
            g_app.lamp_on,
            g_app.fan_pwm,
            g_app.alarm_on);
    RS485_SendString(buf);
}

AppState *App_GetState(void)
{
    g_app.log_count = FlashStore_GetCount();
    return &g_app;
}

u8 App_GetLogRecord(u16 index, FlashLogRecord *rec)
{
    return FlashStore_Read(index, rec);
}
