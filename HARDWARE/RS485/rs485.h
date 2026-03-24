#ifndef __RS485_H
#define __RS485_H

#include "stm32f10x.h"

void RS485_Init(u32 baudrate);
void RS485_SendString(const char *str);

#endif
