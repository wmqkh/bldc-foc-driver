#include "stm32f10x.h"                  // Device header
#include "Commutation.h"

volatile uint16_t DUTY = 25;
volatile uint16_t ARR = 100;

static const int8_t PhaseTable[6][3] =
{
    /*  A    B     C        导通 */
    {   1,  -1,    0  },   /* 0   A+B- */
    {   1,   0,   -1  },   /* 1   A+C-  */
    {   0,   1,   -1  },   /* 2   B+C- */
    {  -1,   1,    0  },   /* 3   B+A- */
    {  -1,   0,    1  },   /* 4   C+A- */
    {   0,  -1,    1  },   /* 5   C+B- */
};

void Phase_Set(uint8_t phase, int8_t dir)   //phase 选哪一相，dir 是表里那个数
{
    switch (phase)
    {
    case 0:                                  //A 相：TIM_Channel_1 / TIM_SetCompare1
        /* 三支：dir==1、dir==-1、dir==0 */
	   if (dir == 1)                                 //dir==1：这相接正，上管斩波
       {
           TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Enable);  //CC1E通道1输出使能：打开上管那一路
           TIM_CCxNCmd(TIM1, TIM_Channel_1, TIM_CCxN_Disable); //CC1NE通道1互补输出使能：关掉下管那一路
           TIM_SetCompare1(TIM1, DUTY);              //CCR1比较值：填 DUTY（占空比），上管按 50% 斩波
       }
	   else if(dir == -1)   //这相接负
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Disable);  //CC1E通道1输出使能：关闭上管那一路
           TIM_CCxNCmd(TIM1, TIM_Channel_1, TIM_CCxN_Enable); //CC1NE通道1互补输出使能：打开下管那一路
           TIM_SetCompare1(TIM1, 0);              //CCR1比较值：下管恒通，填0
	   }
	   else if(dir == 0)    //这相悬空
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Disable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_1, TIM_CCxN_Disable); 
           TIM_SetCompare1(TIM1, 0);              
	   }
        break;

    case 1:                                  //B 相：TIM_Channel_2 / TIM_SetCompare2
        	   if (dir == 1)                                 //dir==1：这相接正，上管斩波
       {
           TIM_CCxCmd(TIM1, TIM_Channel_2, TIM_CCx_Enable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_2, TIM_CCxN_Disable); 
           TIM_SetCompare2(TIM1, DUTY);             
       }
	   else if(dir == -1)
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_2, TIM_CCx_Disable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_2, TIM_CCxN_Enable); 
           TIM_SetCompare2(TIM1, 0);              
	   }
	   else if(dir == 0)
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_2, TIM_CCx_Disable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_2, TIM_CCxN_Disable); 
           TIM_SetCompare2(TIM1, 0);              
	   }
        break;

    case 2:                                  //C 相：TIM_Channel_3 / TIM_SetCompare3
        	   if (dir == 1)                                 //dir==1：这相接正，上管斩波
       {
           TIM_CCxCmd(TIM1, TIM_Channel_3, TIM_CCx_Enable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_3, TIM_CCxN_Disable); 
           TIM_SetCompare3(TIM1, DUTY);           
       }
	   else if(dir == -1)
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_3,  TIM_CCx_Disable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_3, TIM_CCxN_Enable); 
           TIM_SetCompare3(TIM1, 0);              
	   }
	   else if(dir == 0)
	   {
		   TIM_CCxCmd(TIM1, TIM_Channel_3,  TIM_CCx_Disable);  
           TIM_CCxNCmd(TIM1, TIM_Channel_3,  TIM_CCxN_Disable); 
           TIM_SetCompare3(TIM1, 0);              
	   }
        break;
    }
}

void Commutation_Apply(uint8_t step)   //step = 现在第几步（0–5）
{
    //取表里第 step 行，把这一行的三个数分别送给三相
	Phase_Set(0, PhaseTable[step][0]);   //A 相：取第 step 行第 0 列
	Phase_Set(1, PhaseTable[step][1]);   //B 相：取第 step 行第 1 列
	Phase_Set(2, PhaseTable[step][2]);   //C 相：取第 step 行第 2 列

}

static uint8_t Step = 0;        //当前步，只在这个文件里用，所以加 static（静态，别的文件看不见）

/* ① 初始化定时器：开时钟 → 时基 → 开更新中断 → 配 NVIC → 启动 */
void StepTimer_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	
	//配置TIM2时基单元（控制周期）
	TIM_InternalClockConfig(TIM2); //初始化时基单元
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; //声明TIM时基单元结构体
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;//CKD时钟分频：只给死区时间和输入滤波用，不影响计数频率，DIV1 就是不分频
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;//// DIR/CMS计数模式：计数器往上数（边沿对齐）还是上下数（中央对齐），PWM 用向上计数
	TIM_TimeBaseInitStructure.TIM_Period =  ARR - 1;//ARR自动重装器：计数器从 0 数到 ARR 就归零重来，这一个来回就是一个 PWM 周期
	TIM_TimeBaseInitStructure.TIM_Prescaler = 7200 - 1;  //PSC预分频器：把 72MHz 除以 (PSC+1)，得到计数器真正用来计数的时钟
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //RCR重复计数器：溢出几次才产生一次更新事件，0 = 每溢出一次就更新一次
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE); //使能中断
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//分组
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn; //中断通道
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  //启用通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  //抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1; //响应优先级
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM2, ENABLE); //开启定时器
}

/* ② 中断服务函数：函数名一个字都不能改，必须是 TIM2_IRQHandler */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)   //确认是“更新事件”触发的
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);    //先清标志，否则会一直重进
        Step = (Step + 1) % 6;                         //0→1→2→3→4→5→0
        Commutation_Apply(Step);                       //按新的一步改三相
    }
}

