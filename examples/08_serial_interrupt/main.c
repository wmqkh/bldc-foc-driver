#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "PWM.h"

uint8_t RxData;

int main(void)
{
	Serial_Init();
	PWM_Init();
	
	while (1)
	{
		if(Serial_GetRxFlag() == 1)
		{
			RxData = Serial_GetRxData();
			Serial_SendByte(RxData);
		}
		if(RxData == '1')
		{
			TIM_SetCompare1(TIM3, 100);
		}
		else if(RxData == '0')
		{
			TIM_SetCompare1(TIM3, 0);
		}
		else if(RxData == '5')
		{
			TIM_SetCompare1(TIM3, 50);
		}
	}
}
