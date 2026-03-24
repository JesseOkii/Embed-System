#ifndef __DS18B20_H
#define __DS18B20_H

#include "stm32f10x.h"

void DS18B20_Init(void);
u8   DS18B20_ReadTemperature_x10(s16 *temp_x10);

#endif
