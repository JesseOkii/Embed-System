#include "ds18b20.h"
#include "delay.h"

#define DS18B20_PORT GPIOC
#define DS18B20_PIN  GPIO_Pin_1

static void DS18B20_PinOut(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = DS18B20_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    GPIO_Init(DS18B20_PORT, &gpio);
}

static void DS18B20_PinIn(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = DS18B20_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(DS18B20_PORT, &gpio);
}

static void DS18B20_DQ_Write(u8 val)
{
    if(val)
        GPIO_SetBits(DS18B20_PORT, DS18B20_PIN);
    else
        GPIO_ResetBits(DS18B20_PORT, DS18B20_PIN);
}

static u8 DS18B20_DQ_Read(void)
{
    return GPIO_ReadInputDataBit(DS18B20_PORT, DS18B20_PIN);
}

static u8 DS18B20_Reset(void)
{
    u8 retry = 0;

    DS18B20_PinOut();
    DS18B20_DQ_Write(0);
    delay_us(750);
    DS18B20_DQ_Write(1);
    DS18B20_PinIn();
    delay_us(15);

    while(DS18B20_DQ_Read())
    {
        retry++;
        delay_us(1);
        if(retry > 200)
        {
            return 1;
        }
    }

    retry = 0;
    while(!DS18B20_DQ_Read())
    {
        retry++;
        delay_us(1);
        if(retry > 240)
        {
            return 1;
        }
    }
    return 0;
}

static void DS18B20_WriteBit(u8 bit)
{
    DS18B20_PinOut();
    DS18B20_DQ_Write(0);
    if(bit)
    {
        delay_us(5);
        DS18B20_DQ_Write(1);
        delay_us(55);
    }
    else
    {
        delay_us(60);
        DS18B20_DQ_Write(1);
        delay_us(5);
    }
}

static u8 DS18B20_ReadBit(void)
{
    u8 bit;
    DS18B20_PinOut();
    DS18B20_DQ_Write(0);
    delay_us(2);
    DS18B20_DQ_Write(1);
    DS18B20_PinIn();
    delay_us(8);
    bit = DS18B20_DQ_Read();
    delay_us(50);
    return bit;
}

static void DS18B20_WriteByte(u8 dat)
{
    u8 i;
    for(i = 0; i < 8; i++)
    {
        DS18B20_WriteBit(dat & 0x01);
        dat >>= 1;
    }
}

static u8 DS18B20_ReadByte(void)
{
    u8 i, dat = 0;
    for(i = 0; i < 8; i++)
    {
        dat >>= 1;
        if(DS18B20_ReadBit()) dat |= 0x80;
    }
    return dat;
}

void DS18B20_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    gpio.GPIO_Pin   = DS18B20_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    GPIO_Init(DS18B20_PORT, &gpio);
    GPIO_SetBits(DS18B20_PORT, DS18B20_PIN);
}

u8 DS18B20_ReadTemperature_x10(s16 *temp_x10)
{
    u8 tl, th;
    s16 raw;
    long val;

    if(temp_x10 == 0) return 1;
    if(DS18B20_Reset()) return 2;

    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0x44);
    delay_ms(750);

    if(DS18B20_Reset()) return 3;
    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0xBE);

    tl = DS18B20_ReadByte();
    th = DS18B20_ReadByte();
    raw = ((s16)th << 8) | tl;

    val = (long)raw * 10;
    val /= 16;
    *temp_x10 = (s16)val;
    return 0;
}
