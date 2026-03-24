#ifndef __FAN_H
#define __FAN_H

#include "stm32f10x.h"

void FAN_Init(void);
void FAN_SetDuty(u8 duty_percent);
u8   FAN_GetDuty(void);

#endif
