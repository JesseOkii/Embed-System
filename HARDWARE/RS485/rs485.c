#include "rs485.h"
#include "delay.h"

#define RS485_DE_PORT GPIOC
#define RS485_DE_PIN  GPIO_Pin_5

static void RS485_DE_Set(u8 en)
{
    if(en) GPIO_SetBits(RS485_DE_PORT, RS485_DE_PIN);
    else   GPIO_ResetBits(RS485_DE_PORT, RS485_DE_PIN);
}

void RS485_Init(u32 baudrate)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_USART1, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = RS485_DE_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RS485_DE_PORT, &gpio);
    RS485_DE_Set(0);

    usart.USART_BaudRate = baudrate;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &usart);
    USART_Cmd(USART1, ENABLE);
}

void RS485_SendString(const char *str)
{
    if(str == 0) return;

    RS485_DE_Set(1);
    delay_us(50);
    while(*str)
    {
        USART_SendData(USART1, (u16)(*str));
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        str++;
    }
    while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    delay_us(50);
    RS485_DE_Set(0);
}
