#include "stm32f10x.h"
#include "delay.h"
#include "sys.h"
#include "lcd.h"
#include "gui.h"
#include "app.h"
#include "ui.h"
#include "key.h"

static void IWDG_Config(void)
{
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
    IWDG_SetPrescaler(IWDG_Prescaler_64);
    IWDG_SetReload(625);
    IWDG_ReloadCounter();
    IWDG_Enable();
}

int main(void)
{
    u16 key_tick = 0;
    u16 ui_tick = 0;
    u16 sensor_tick = 0;
    u16 ctrl_tick = 0;
    u16 log_tick = 0;
    u16 rs485_tick = 0;
    AppState *st;

    SystemInit();
    delay_init(72);
    LCD_Init();
    UI_Init();
    App_Init();
    IWDG_Config();
    UI_Draw();

    while(1)
    {
        delay_ms(20);
        App_Tick20ms();

        key_tick += 20;
        ui_tick += 20;
        sensor_tick += 20;
        ctrl_tick += 20;
        log_tick += 20;
        rs485_tick += 20;

        if(key_tick >= 60)
        {
            key_tick = 0;
            {
                u8 key = KEY_Scan();
                if(key)
                {
                    App_HandleKey(key);
                    UI_Draw();
                }
            }
        }

        if(sensor_tick >= 1000)
        {
            sensor_tick = 0;
            App_SampleSensors();
        }

        if(ctrl_tick >= 500)
        {
            ctrl_tick = 0;
            App_UpdateControl();
        }

        if(ui_tick >= 500)
        {
            ui_tick = 0;
            UI_Draw();
        }

        st = App_GetState();
        if(log_tick >= (u16)(st->log_interval_sec * 1000UL))
        {
            log_tick = 0;
            App_PeriodicLog();
        }

        if(rs485_tick >= 5000)
        {
            rs485_tick = 0;
            App_RS485Report();
        }

        IWDG_ReloadCounter();
    }
}
