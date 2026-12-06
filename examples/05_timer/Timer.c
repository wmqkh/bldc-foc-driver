#include "stm32f10x.h"                  // Device header


void TIMER_Init(void) //初始化定时中断
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE); //开启APB1上Tim2始终
	
	TIM_InternalClockConfig(TIM2);
	
	TIM_TimeBaseInitTypeDef TIM_TimBaseInitStructure;
	TIM_TimBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1 ;
	TIM_TimBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimBaseInitStructure.TIM_Period = 10000 - 1;  //ARR自动重装器
	TIM_TimBaseInitStructure.TIM_Prescaler = 7200 - 1;  //PSC预分频器
	TIM_TimBaseInitStructure.TIM_RepetitionCounter = 0;  //重复计数器
	TIM_TimeBaseInit(TIM2, &TIM_TimBaseInitStructure);
	
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE); //使能中断
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn; //中断通道
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  //启用通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  //抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1; //响应优先级
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM2, ENABLE); //开启定时器
}

void  TIM2_IRQHandler(void) //定时器2中断函数
{
	if(TIM_GetITStatus(TIM2 ,TIM_IT_Update) == SET)
	{			
		if(GPIO_ReadOutputDataBit(GPIOA,GPIO_Pin_1) == 0)
		{
		GPIO_SetBits(GPIOA, GPIO_Pin_1);
	    }
	else
	{
		GPIO_ResetBits(GPIOA,GPIO_Pin_1);
	}
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);		
	}
}
