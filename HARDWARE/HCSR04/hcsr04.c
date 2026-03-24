#include "hcsr04.h"
#include "delay.h"

#define HCSR04_TRIG_PORT GPIOB
#define HCSR04_TRIG_PIN  GPIO_Pin_0
#define HCSR04_ECHO_PORT GPIOB
#define HCSR04_ECHO_PIN  GPIO_Pin_1

void HCSR04_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    gpio.GPIO_Pin = HCSR04_TRIG_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(HCSR04_TRIG_PORT, &gpio);

    gpio.GPIO_Pin = HCSR04_ECHO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(HCSR04_ECHO_PORT, &gpio);

    GPIO_ResetBits(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN);
}

u8 HCSR04_ReadDistance_x10(u16 *distance_x10)
{
    u32 timeout;
    u32 width_us = 0;

    if(distance_x10 == 0) return 1;

    GPIO_ResetBits(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN);
    delay_us(2);
    GPIO_SetBits(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN);
    delay_us(15);
    GPIO_ResetBits(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN);

    timeout = 0;
    while(GPIO_ReadInputDataBit(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN) == Bit_RESET)
    {
        delay_us(1);
        timeout++;
        if(timeout > 30000) return 2;
    }

    timeout = 0;
    while(GPIO_ReadInputDataBit(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN) == Bit_SET)
    {
        delay_us(1);
        width_us++;
        timeout++;
        if(timeout > 30000) break;
    }

    *distance_x10 = (u16)((width_us * 10UL) / 58UL);
    return 0;
}
