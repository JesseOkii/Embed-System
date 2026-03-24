#include "bmp280.h"
#include "myiic.h"

#define BMP280_ADDR_W 0xEC
#define BMP280_ADDR_R 0xED

static u16 dig_T1;
static s16 dig_T2;
static s16 dig_T3;
static u16 dig_P1;
static s16 dig_P2;
static s16 dig_P3;
static s16 dig_P4;
static s16 dig_P5;
static s16 dig_P6;
static s16 dig_P7;
static s16 dig_P8;
static s16 dig_P9;
static s32 t_fine;

static void BMP280_ReadBuf(u8 reg, u8 *buf, u8 len)
{
    u8 i;
    IIC_Start();
    IIC_Send_Byte(BMP280_ADDR_W);
    IIC_Wait_Ack();
    IIC_Send_Byte(reg);
    IIC_Wait_Ack();
    IIC_Start();
    IIC_Send_Byte(BMP280_ADDR_R);
    IIC_Wait_Ack();
    for(i = 0; i < len; i++)
    {
        if(i != len - 1) buf[i] = IIC_Read_Byte(1);
        else             buf[i] = IIC_Read_Byte(0);
    }
    IIC_Stop();
}

static u8 BMP280_ReadReg(u8 reg)
{
    u8 val = 0;
    BMP280_ReadBuf(reg, &val, 1);
    return val;
}

static void BMP280_WriteReg(u8 reg, u8 val)
{
    IIC_Write_One_Byte(BMP280_ADDR_W, reg, val);
}

static void BMP280_ReadCalib(void)
{
    u8 b[24];
    BMP280_ReadBuf(0x88, b, 24);

    dig_T1 = (u16)((b[1] << 8) | b[0]);
    dig_T2 = (s16)((b[3] << 8) | b[2]);
    dig_T3 = (s16)((b[5] << 8) | b[4]);
    dig_P1 = (u16)((b[7] << 8) | b[6]);
    dig_P2 = (s16)((b[9] << 8) | b[8]);
    dig_P3 = (s16)((b[11] << 8) | b[10]);
    dig_P4 = (s16)((b[13] << 8) | b[12]);
    dig_P5 = (s16)((b[15] << 8) | b[14]);
    dig_P6 = (s16)((b[17] << 8) | b[16]);
    dig_P7 = (s16)((b[19] << 8) | b[18]);
    dig_P8 = (s16)((b[21] << 8) | b[20]);
    dig_P9 = (s16)((b[23] << 8) | b[22]);
}

u8 BMP280_Init(void)
{
    u8 id;
    IIC_Init();
    id = BMP280_ReadReg(0xD0);
    if(id != 0x58)
    {
        return 1;
    }

    BMP280_WriteReg(0xE0, 0xB6);
    BMP280_ReadCalib();

    BMP280_WriteReg(0xF4, 0x27);
    BMP280_WriteReg(0xF5, 0xA0);
    return 0;
}

u8 BMP280_ReadTemperaturePressure(s32 *temp_x100, u32 *press_pa)
{
    s32 adc_T, adc_P;
    s32 var1, var2, T;
    long long pvar1, pvar2, p;
    u8 data[6];

    BMP280_ReadBuf(0xF7, data, 6);
    adc_P = ((u32)data[0] << 12) | ((u32)data[1] << 4) | (data[2] >> 4);
    adc_T = ((u32)data[3] << 12) | ((u32)data[4] << 4) | (data[5] >> 4);

    var1 = ((((adc_T >> 3) - ((s32)dig_T1 << 1))) * ((s32)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((s32)dig_T1)) * ((adc_T >> 4) - ((s32)dig_T1))) >> 12) * ((s32)dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;

    pvar1 = ((long long)t_fine) - 128000;
    pvar2 = pvar1 * pvar1 * (long long)dig_P6;
    pvar2 = pvar2 + ((pvar1 * (long long)dig_P5) << 17);
    pvar2 = pvar2 + (((long long)dig_P4) << 35);
    pvar1 = ((pvar1 * pvar1 * (long long)dig_P3) >> 8) + ((pvar1 * (long long)dig_P2) << 12);
    pvar1 = (((((long long)1) << 47) + pvar1)) * ((long long)dig_P1) >> 33;

    if(pvar1 == 0)
    {
        return 1;
    }

    p = 1048576 - adc_P;
    p = (((p << 31) - pvar2) * 3125) / pvar1;
    pvar1 = (((long long)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    pvar2 = (((long long)dig_P8) * p) >> 19;
    p = ((p + pvar1 + pvar2) >> 8) + (((long long)dig_P7) << 4);

    if(temp_x100) *temp_x100 = T;
    if(press_pa)  *press_pa  = (u32)(p / 256);
    return 0;
}
