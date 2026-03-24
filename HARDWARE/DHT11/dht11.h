#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

void DHT11_Init(void);
u8   DHT11_Read(u8 *humi_int, u8 *humi_dec, u8 *temp_int, u8 *temp_dec);

#endif
