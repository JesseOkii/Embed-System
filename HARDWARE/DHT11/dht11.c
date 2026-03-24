#include "dht11.h"
#include "delay.h"

#define DHT11_PORT GPIOC
#define DHT11_PIN  GPIO_Pin_4

static void DHT11_PinOut(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(DHT11_PORT, &gpio);
}

static void DHT11_PinIn(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(DHT11_PORT, &gpio);
}

static void DHT11_Write(u8 val)
{
    if(val)
        GPIO_SetBits(DHT11_PORT, DHT11_PIN);
    else
        GPIO_ResetBits(DHT11_PORT, DHT11_PIN);
}

static u8 DHT11_ReadPin(void)
{
    return GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN);
}

void DHT11_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    gpio.GPIO_Pin   = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(DHT11_PORT, &gpio);
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);
}

static u8 DHT11_CheckResponse(void)
{
    u16 retry = 0;
    while(DHT11_ReadPin() && retry < 100)
    {
        retry++;
        delay_us(1);
    }
    if(retry >= 100) return 1;

    retry = 0;
    while(!DHT11_ReadPin() && retry < 100)
    {
        retry++;
        delay_us(1);
    }
    if(retry >= 100) return 2;
    return 0;
}

static u8 DHT11_ReadByte(void)
{
    u8 i;
    u8 dat = 0;
    for(i = 0; i < 8; i++)
    {
        while(!DHT11_ReadPin());
        delay_us(35);
        dat <<= 1;
        if(DHT11_ReadPin())
        {
            dat |= 1;
            while(DHT11_ReadPin());
        }
    }
    return dat;
}

u8 DHT11_Read(u8 *humi_int, u8 *humi_dec, u8 *temp_int, u8 *temp_dec)
{
    u8 buf[5];

    DHT11_PinOut();
    DHT11_Write(0);
    delay_ms(20);
    DHT11_Write(1);
    delay_us(30);
    DHT11_PinIn();

    if(DHT11_CheckResponse() != 0)
    {
        return 1;
    }

    buf[0] = DHT11_ReadByte();
    buf[1] = DHT11_ReadByte();
    buf[2] = DHT11_ReadByte();
    buf[3] = DHT11_ReadByte();
    buf[4] = DHT11_ReadByte();

    if((u8)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
    {
        return 2;
    }

    if(humi_int) *humi_int = buf[0];
    if(humi_dec) *humi_dec = buf[1];
    if(temp_int) *temp_int = buf[2];
    if(temp_dec) *temp_dec = buf[3];
    return 0;
}
