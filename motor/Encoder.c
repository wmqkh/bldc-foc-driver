// Encoder.c
#include "stm32f10x.h"                  // Device header

#include "Encoder.h"

void Encoder_Init(void)
{
	//开启时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	//配置时基单元
	
	/*TIM_InternalClockConfig(TIM3); //定时器内部时钟配置*/
	/*不需要，因为编码器接口会托管时钟，编码器接口实际上带方向控制的外部时钟*/
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; //声明TIM时基单元结构体
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;//CKD时钟分频：只给死区时间和输入滤波用，不影响计数频率，DIV1 就是不分频
	//计数模式被编码器托管，用不上
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;//// DIR/CMS计数模式：计数器往上数（边沿对齐）还是上下数（中央对齐），PWM 用向上计数
	//满量程计数，计数范围大
	TIM_TimeBaseInitStructure.TIM_Period =  65536 - 1;//ARR自动重装器：计数器从 0 数到 ARR 就归零重来，这一个来回就是一个 PWM 周期
	//不分频
	TIM_TimeBaseInitStructure.TIM_Prescaler = 1 - 1;  //PSC预分频器：把 72MHz 除以 (PSC+1)，得到计数器真正用来计数的时钟
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //RCR重复计数器：溢出几次才产生一次更新事件，0 = 每溢出一次就更新一次c(仅限高级计时器有用)
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);
	
	//配置输入捕获单元
	TIM_ICInitTypeDef TIM_ICInitStructure; //声明 TIM输入捕获通道结构体
	TIM_ICStructInit(&TIM_ICInitStructure); //给结构体变量赋初始值，防止漏填的字段变成栈内存中的随机值
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;  //数字滤波：按设定频率连续采样 N 次，只有 N 次电平一致才算一个有效边沿
	TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;   //普通捕获：捕获上升沿/下降沿/双边沿；编码器模式：只表示“这一路反不反相”（1 = 取反，相当于把 A/B 对调，方向整体翻转）
	//TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1 ;//普通捕获：每 1/2/4/8 个边沿才产生一次捕获事件，编码器模式下无效
	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI; //输入从哪个脚进来：00=输出模式、01=直接 TIx（IC1←TI1）、10=间接（IC1←TI2）、11=TRC
	TIM_ICInit(TIM3, &TIM_ICInitStructure);
	
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICFilter = 0xF; 
	TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;   
	//TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1 ;
	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI; //输入从哪个脚进来：00=输出模式、01=直接 TIx（IC1←TI1）、10=间接（IC1←TI2）、11=TRC
	TIM_ICInit(TIM3, &TIM_ICInitStructure);
	
	//配置编码器接口
	TIM_EncoderInterfaceConfig(TIM3, TIM_EncoderMode_TI12, TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
	
	//开启定时器
	TIM_Cmd(TIM3, ENABLE);
}


int16_t Encoder_GetDelta(void)
{
    static int16_t last = 0;
    int16_t now = (int16_t)TIM_GetCounter(TIM3);   // 库函数读 CNT
    int16_t d = (int16_t)(now - last);
    last = now;
    return d;
}

