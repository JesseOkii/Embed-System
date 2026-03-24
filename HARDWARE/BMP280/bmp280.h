#ifndef __BMP280_H
#define __BMP280_H

#include "stm32f10x.h"

u8 BMP280_Init(void);
u8 BMP280_ReadTemperaturePressure(s32 *temp_x100, u32 *press_pa);

#endif
