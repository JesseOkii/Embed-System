#ifndef __HCSR04_H
#define __HCSR04_H

#include "stm32f10x.h"

void HCSR04_Init(void);
u8   HCSR04_ReadDistance_x10(u16 *distance_x10);

#endif
