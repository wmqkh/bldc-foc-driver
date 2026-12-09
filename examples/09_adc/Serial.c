#include "stm32f10x.h"                  // Device header
#include <stdio.h>

uint8_t Serial_RxData;
uint8_t Serial_Rxflag;

void Serial_Init(void) //初始化USART
{
	//第一步开启时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);//开启USART1时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//开启GPIOA时钟
	
	//初始化GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; //复用推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; //上拉输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	//初始化USART
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;//初始化波特率
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//硬件流控
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;//选择发送接收模式
	USART_InitStructure.USART_Parity = USART_Parity_No;//选择校验位
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//停止位长度
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//选择字长
	USART_Init(USART1, &USART_InitStructure);
	
	//开启中断
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启RXNE标志位到NVIC的输出

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);	//分组设置优先级
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;//选中 USART1 这个中断通道
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;//使能该通道：置位 NVIC->ISER 中对应位
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;//响应优先级
	NVIC_Init(&NVIC_InitStructure);//把初始化数据写入NVIC
	
	USART_Cmd(USART1, ENABLE);//开启USART1
}
//在中断函数中接收数据
void USART1_IRQHandler(void)//中断服务函数：收到字节时，硬件自动跳到这里
{
	if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)//查询RXNE状态位如果RXNE置1（接收数据寄存器里有没读走的字节）
	{
		Serial_RxData = USART_ReceiveData(USART1); //读取数据
		Serial_Rxflag = 1; //标志还有未读取字节
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);//清除NVIC 里的“中断挂起位” 读取时已由硬件自动删除，保险
	}
}
uint8_t Serial_GetRxFlag(void)  //检查是否有未处理字节
{
	if(Serial_Rxflag == 1)// 如果有
	{
		Serial_Rxflag = 0; //取走“有未处理字节这个通知”，并标注没有了（因为后续会处理）
		return 1;//给函数调用者返还“还有未处理字节”的信息
	}
	return 0;//没有未处理字节，给函数调用者返还“没有未处理字节”的信息
}
uint8_t Serial_GetRxData(void)//读取RxData里的字节
{
	return Serial_RxData;
}


//发送单个字符数据函数
void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);//发送uint8_t Byte的数据
	while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);//等待发送数据寄存器空
}

//发送数组
void Serial_SendArray(uint8_t *Array, uint8_t Length)
{
	uint8_t i;
	for(i = 0; i < Length; i++)
	{
		Serial_SendByte(Array[i]);
	}
}
//发送字符串
void Serial_SendString(char *String)
{
	uint8_t i;
	for(i = 0; String[i] != '\0'; i++)
	{
		Serial_SendByte(String[i]);
	}
}


//重定向fputc
int fputc(int ch, FILE *f)
{
	Serial_SendByte(ch);
	return ch;
}


