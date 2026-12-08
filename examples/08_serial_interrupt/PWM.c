#include "stm32f10x.h"                  // Device header



void PWM_Init(void)
{
	//第一步 初始化TIM3
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); //开启APB1上Tim3的内部时钟
	
	TIM_InternalClockConfig(TIM3); //初始化时基单元，TIM3——CH1占用PA6GPIO口输出
	
	TIM_TimeBaseInitTypeDef TIM_TimBaseInitStructure;
	TIM_TimBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1 ;
	TIM_TimBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimBaseInitStructure.TIM_Period = 100 - 1;  //ARR自动重装器
	TIM_TimBaseInitStructure.TIM_Prescaler = 720 - 1;  //PSC预分频器
	TIM_TimBaseInitStructure.TIM_RepetitionCounter = 0;  //重复计数器
	TIM_TimeBaseInit(TIM3, &TIM_TimBaseInitStructure);
	
	//第二步，初始化输出比较单元
	TIM_OCInitTypeDef TIM_OCInitStructure; //TIM结构体
	TIM_OCStructInit(&TIM_OCInitStructure); //给结构体变量赋初始值
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;  //设置输出比较模式
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//设置输出比较的极性
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //输出使能
	TIM_OCInitStructure.TIM_Pulse = 50;//设置CCR//捕获比较寄存器
	TIM_OC1Init(TIM3, &TIM_OCInitStructure);
	
	//第三步，初始化PA6引脚
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode =  GPIO_Mode_AF_PP;//复用开漏输出，这里输出控制权来自片上外设（及PWM）
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	
	//启动定时器
	TIM_Cmd(TIM3, ENABLE); 

}

