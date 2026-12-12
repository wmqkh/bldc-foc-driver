#ifndef __COMMUTATION_H
#define __COMMUTATION_H

#include "stm32f10x.h"                       

void Phase_Set(uint8_t phase, int8_t dir);    
void Commutation_Apply(uint8_t step); 
void TIM2_IRQHandler(void);
void StepTimer_Init(void);
extern volatile uint16_t DUTY;
extern volatile uint16_t ARR;


#endif
