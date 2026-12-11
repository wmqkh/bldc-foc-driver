#include "stm32f10x.h"                  // Device header



void BLDC_Init(void) //初始化电机控制程序的定时器及IO
{
	//开启时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1 | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
	
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  //复用推挽输出，把PWM的数据传输出去
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10;  //PA8对应PWM1_CH1
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  //复用推挽输出，把PWM的数据传输出去
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;    //PB13对应PWM1_CH1N
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	//配置TIM1时基单元（控制周期）
	TIM_InternalClockConfig(TIM1); //初始化时基单元
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; //声明TIM时基单元结构体
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;//CKD时钟分频：只给死区时间和输入滤波用，不影响计数频率，DIV1 就是不分频
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;//// DIR/CMS计数模式：计数器往上数（边沿对齐）还是上下数（中央对齐），PWM 用向上计数
	TIM_TimeBaseInitStructure.TIM_Period =  50 - 1;//ARR自动重装器：计数器从 0 数到 ARR 就归零重来，这一个来回就是一个 PWM 周期
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;  //PSC预分频器：把 72MHz 除以 (PSC+1)，得到计数器真正用来计数的时钟
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //RCR重复计数器：溢出几次才产生一次更新事件，0 = 每溢出一次就更新一次
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStructure);
	
	//配置TIM1输出比较通道（控制周期里高电平占比）
	TIM_OCInitTypeDef TIM_OCInitStructure; //声明 TIM输出比较通道结构体
	TIM_OCStructInit(&TIM_OCInitStructure); //给结构体变量赋初始值，防止漏填的字段变成栈内存中的随机值
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;  //设置输出比较模式  PWM1：CNT<CCR1 时出高电平，CNT≥CCR1 时出低电平
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//设置输出比较的极性，高电平有效
	TIM_OCInitStructure.TIM_OCNPolarity  = TIM_OCNPolarity_High;  /* CCER.CC1NP=0，CH1N 也高有效 */
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //CH1通道（PA8）输出使能
	TIM_OCInitStructure.TIM_Pulse = 25;//设置CCR（捕获比较寄存器），控制占空比
	TIM_OCInitStructure.TIM_OutputNState =  TIM_OutputNState_Enable; /*CH1N 互补通道（PB13）使能*/
	TIM_OCInitStructure.TIM_OCIdleState  = TIM_OCIdleState_Reset;  // 空闲状态：总闸关了以后，CH1 停在低电平（安全停机）
    TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset; // 空闲状态：总闸关了以后，CH1N 也停在低电平
	TIM_OC1Init(TIM1, &TIM_OCInitStructure);
	TIM_OC2Init(TIM1, &TIM_OCInitStructure);
	TIM_OC3Init(TIM1, &TIM_OCInitStructure);
	
	//配置TIM1死区和刹车
	TIM_BDTRInitTypeDef TIM_BDTRInitStructure;  //声明TIM死区结构体
    TIM_BDTRInitStructure.TIM_OSSRState       = TIM_OSSRState_Enable;      // OSSR（运行模式下通道关闭时的输出状态）：运行中某个通道被单独关掉时，引脚是拉低（Enable）还是断开浮空（Disable）
	//此处前面配置了总闸关了以后，CH1 停在低电平（安全停机）,所以设置为Enable，下面同理
    TIM_BDTRInitStructure.TIM_OSSIState       = TIM_OSSIState_Enable;      // OSSI（空闲（总闸=0）时的输出状态）：总闸关掉时，引脚是按空闲电平拉低（Enable）还是断开浮空（Disable）
    TIM_BDTRInitStructure.TIM_LOCKLevel       = TIM_LOCKLevel_OFF;          // LOCK（寄存器锁定级别）：锁定这几个寄存器防止程序跑飞改写，OFF 不锁，调通了可改 Level_1
    TIM_BDTRInitStructure.TIM_DeadTime        = 72;                         // DTG（死区发生器）=72 → 72 × 13.9ns ≈ 1µs 死区（CKD=DIV1 时）
    TIM_BDTRInitStructure.TIM_Break           = TIM_Break_Disable;          // BKE（刹车输入使能），没接就不用它
    TIM_BDTRInitStructure.TIM_BreakPolarity   = TIM_BreakPolarity_High;     // BKP（刹车信号极性（高有效/低有效））：刹车信号高电平有效，BKE 关着时这一项不起作用
    TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;// AOE（自动输出使能）：刹车后自动恢复输出，Disable = 出事后必须我们手动重开 MOE
    TIM_BDTRConfig(TIM1, &TIM_BDTRInitStructure);
	
	
	TIM_CtrlPWMOutputs(TIM1, ENABLE);
	//启动定时器
	TIM_Cmd(TIM1, ENABLE); 

	
}
