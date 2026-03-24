#ifndef __LIGHT_H
#define __LIGHT_H

#include "stm32f10x.h"

void LIGHT_Init(void);
u16  LIGHT_ReadRaw(void);
u16  LIGHT_ReadPercent_x10(void);

#endif
