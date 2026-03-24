#include "beep.h"

static u16 g_beep_freq = 2000;

void BEEP_Init(void)
{
    GPIO_InitTypeDef gpio;
    TIM_TimeBaseInitTypeDef tim;
    TIM_OCInitTypeDef oc;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_TIM1, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    TIM_TimeBaseStructInit(&tim);
    tim.TIM_Prescaler = 72 - 1;
    tim.TIM_Period = (1000000UL / g_beep_freq) - 1;
    tim.TIM_CounterMode = TIM_CounterMode_Up;
    tim.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM1, &tim);

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse = tim.TIM_Period / 2;
    oc.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM1, &oc);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, DISABLE);
}

void BEEP_SetFreq(u16 freq_hz)
{
    u16 arr;
    if(freq_hz < 100)  freq_hz = 100;
    if(freq_hz > 5000) freq_hz = 5000;
    g_beep_freq = freq_hz;
    arr = (1000000UL / g_beep_freq) - 1;
    TIM1->ARR = arr;
    TIM1->CCR1 = arr / 2;
}

void BEEP_On(void)
{
    TIM_Cmd(TIM1, ENABLE);
}

void BEEP_Off(void)
{
    TIM_Cmd(TIM1, DISABLE);
}
