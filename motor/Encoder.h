#ifndef __ENCODER_H
#define __ENCODER_H
#include "stm32f10x.h"


void Encoder_Init(void);
int16_t Encoder_GetDelta(void);   // 读一次差值，正转正、反转负


#endif

