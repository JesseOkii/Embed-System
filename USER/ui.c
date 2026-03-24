#include "ui.h"
#include "app.h"
#include "lcd.h"
#include "gui.h"
#include <stdio.h>

static void UI_ShowLine(u16 y, const char *text, u16 color)
{
    Show_Str(6, y, color, BLACK, (u8 *)text, 16, 0);
}

void UI_Init(void)
{
    LCD_Clear(BLACK);
}

static void UI_DrawOverview(AppState *s)
{
    char buf[64];
    int temp_frac;

    UI_ShowLine(6,  "Weather Greenhouse Monitor", YELLOW);

    sprintf(buf, "AUTO:%s  SEC:%s", s->auto_mode ? "ON" : "OFF", s->security_armed ? "ARM" : "OFF");
    UI_ShowLine(32, buf, CYAN);

    temp_frac = s->temp_x10 >= 0 ? (s->temp_x10 % 10) : -(s->temp_x10 % 10);
    sprintf(buf, "Temp : %3d.%d C", s->temp_x10 / 10, temp_frac);
    UI_ShowLine(58, buf, WHITE);

    sprintf(buf, "Humi : %3d.%d %%", s->humi_x10 / 10, s->humi_x10 % 10);
    UI_ShowLine(84, buf, WHITE);

    sprintf(buf, "Press: %4d.%d hPa", (int)(s->press_pa / 100), (int)((s->press_pa % 100) / 10));
    UI_ShowLine(110, buf, WHITE);

    sprintf(buf, "Light: %3d.%d %%", s->light_x10 / 10, s->light_x10 % 10);
    UI_ShowLine(136, buf, WHITE);

    sprintf(buf, "Dist : %3d.%d cm", s->distance_x10 / 10, s->distance_x10 % 10);
    UI_ShowLine(162, buf, WHITE);

    sprintf(buf, "Heat:%d  Lamp:%d  Fan:%3d%%", s->heater_on, s->lamp_on, s->fan_pwm);
    UI_ShowLine(188, buf, GREEN);

    sprintf(buf, "Alarm:%s", s->alarm_on ? "ON" : "OFF");
    UI_ShowLine(214, buf, s->alarm_on ? RED : GREEN);

    sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d", s->now.year, s->now.month, s->now.day, s->now.hour, s->now.minute, s->now.second);
    UI_ShowLine(240, buf, MAGENTA);

    UI_ShowLine(284, "K0:Page K1:Auto WK:Ack", GRAY);
}

static void UI_DrawSettings(AppState *s)
{
    char buf[64];

    UI_ShowLine(6,  "Settings", YELLOW);

    sprintf(buf, "%c Temp set : %3d.%d C", s->edit_index == 0 ? '>' : ' ', s->temp_set_x10 / 10, s->temp_set_x10 % 10);
    UI_ShowLine(38, buf, WHITE);

    sprintf(buf, "%c Light set: %3d.%d %%", s->edit_index == 1 ? '>' : ' ', s->light_set_x10 / 10, s->light_set_x10 % 10);
    UI_ShowLine(70, buf, WHITE);

    sprintf(buf, "%c Temp high: %3d.%d C", s->edit_index == 2 ? '>' : ' ', s->temp_high_alarm_x10 / 10, s->temp_high_alarm_x10 % 10);
    UI_ShowLine(102, buf, WHITE);

    sprintf(buf, "%c Temp low : %3d.%d C", s->edit_index == 3 ? '>' : ' ', s->temp_low_alarm_x10 / 10, s->temp_low_alarm_x10 % 10);
    UI_ShowLine(134, buf, WHITE);

    sprintf(buf, "%c Sec delta: %3d.%d cm", s->edit_index == 4 ? '>' : ' ', s->security_delta_x10 / 10, s->security_delta_x10 % 10);
    UI_ShowLine(166, buf, WHITE);

    sprintf(buf, "%c Log intvl: %3d s", s->edit_index == 5 ? '>' : ' ', s->log_interval_sec);
    UI_ShowLine(198, buf, WHITE);

    UI_ShowLine(244, "K1:Next item  WK:Change", CYAN);
    UI_ShowLine(270, "K0:Next page", CYAN);
}

static void UI_DrawLogs(AppState *s)
{
    char buf[64];
    FlashLogRecord rec;
    int temp_frac;

    UI_ShowLine(6, "Log Viewer", YELLOW);
    sprintf(buf, "Index: %d / %d", s->log_count == 0 ? 0 : (s->log_view_index + 1), s->log_count);
    UI_ShowLine(32, buf, CYAN);

    if(s->log_count == 0)
    {
        UI_ShowLine(72, "No log record in flash.", RED);
        UI_ShowLine(280, "K0:Page", GRAY);
        return;
    }

    if(App_GetLogRecord(s->log_view_index, &rec) != 0)
    {
        UI_ShowLine(72, "Read log failed.", RED);
        return;
    }

    sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d", rec.year, rec.month, rec.day, rec.hour, rec.minute, rec.second);
    UI_ShowLine(64, buf, WHITE);

    temp_frac = rec.temp_x10 >= 0 ? (rec.temp_x10 % 10) : -(rec.temp_x10 % 10);
    sprintf(buf, "Temp : %3d.%d C", rec.temp_x10 / 10, temp_frac);
    UI_ShowLine(96, buf, WHITE);

    sprintf(buf, "Humi : %3d.%d %%", rec.humi_x10 / 10, rec.humi_x10 % 10);
    UI_ShowLine(128, buf, WHITE);

    sprintf(buf, "Press: %4d.%d hPa", rec.press_hpa_x10 / 10, rec.press_hpa_x10 % 10);
    UI_ShowLine(160, buf, WHITE);

    sprintf(buf, "Light: %3d.%d %%", rec.light_x10 / 10, rec.light_x10 % 10);
    UI_ShowLine(192, buf, WHITE);

    sprintf(buf, "Dist : %3d.%d cm", rec.distance_x10 / 10, rec.distance_x10 % 10);
    UI_ShowLine(224, buf, WHITE);

    sprintf(buf, "Heat:%d Lamp:%d Fan:%d%% Alarm:%d", (rec.flags & 0x0001) ? 1 : 0, (rec.flags & 0x0002) ? 1 : 0, rec.fan_pwm, (rec.flags & 0x0004) ? 1 : 0);
    UI_ShowLine(256, buf, GREEN);

    UI_ShowLine(288, "K1:Prev WK:Next K0:Page", GRAY);
}

void UI_Draw(void)
{
    AppState *s = App_GetState();
    LCD_Clear(BLACK);

    if(s->page == PAGE_OVERVIEW)      UI_DrawOverview(s);
    else if(s->page == PAGE_SETTINGS) UI_DrawSettings(s);
    else                              UI_DrawLogs(s);
}
