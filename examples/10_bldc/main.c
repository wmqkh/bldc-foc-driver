#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "BLDC.h"
#include "Commutation.h"
#include "Serial.h"

uint16_t RxData;


int main(void)
{
	
    BLDC_Init();
    Commutation_Apply(0);
    StepTimer_Init(); 
	Serial_Init();
	printf("USART2 ok\r\n");
	
	while (1)
	{
		if (Serial_GetRxFlag() == 1)			//检查串口接收数据的标志位
		{
			RxData = Serial_GetRxData();		//获取串口接收的数据
			if(RxData == '0')
			{
				DUTY = 0;
			}
			else if(RxData == '1')
			{
				DUTY = 50;
			}
			else if(RxData == '5')
			{
				DUTY = 25;
			}
			else if(RxData == 'a')
			{
				ARR = 50;
				TIM_SetAutoreload(TIM2, ARR - 1);
			}
			else if(RxData == 'd')
			{
				ARR = 100;
				TIM_SetAutoreload(TIM2, ARR - 1);
			}
		}
	}
}
