#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "BLDC.h"
#include "Commutation.h"
#include "Serial.h"
#include "Encoder.h"

volatile uint8_t Flag_100ms = 0;   

void Tick_Init(void)
{
    TIM_TimeBaseInitTypeDef s;
    NVIC_InitTypeDef n;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);   // TIM4 在 APB1

    TIM_TimeBaseStructInit(&s);
    s.TIM_Prescaler = 7200 - 1;            // 72MHz → 10 kHz
    s.TIM_Period   = 1000 - 1;             // 10 kHz → 10 Hz（100 ms）
    s.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &s);

    TIM_ClearFlag(TIM4, TIM_FLAG_Update);  // 清掉配置过程中产生的更新标志
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);

    n.NVIC_IRQChannel = TIM4_IRQn;
    n.NVIC_IRQChannelPreemptionPriority = 2;   // 比 TIM1/TIM2/串口(1)低一级
    n.NVIC_IRQChannelSubPriority = 2;
    n.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&n);

    TIM_Cmd(TIM4, ENABLE);
}

void TIM4_IRQHandler(void)            
{
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
    {
        Flag_100ms = 1;                    
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
    }
}


int main(void)
{
	
    Serial_Init();
    Encoder_Init();
    Tick_Init();                          

    printf("USART2 ok\r\n");              

    while (1)
    {
		if (Flag_100ms) 
		{                
            Flag_100ms = 0;
            printf("d=%d\r\n", Encoder_GetDelta());
        }
    }
}

