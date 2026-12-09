#include "stm32f10x.h"                  // Device header


void AD_Init(void)//AD转换器初始化函数
{
	//开启时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	
	RCC_ADCCLKConfig(RCC_PCLK2_Div6); //配置ADC的时钟为6分频
	
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; //模拟输入模式，防止GPIO对模拟电压的干扰
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	//选择规则组输入通道
	ADC_RegularChannelConfig(ADC1, ADC_Channel_16, 1, ADC_SampleTime_239Cycles5);
	
	//用结构体初始化ADC
	ADC_InitTypeDef ADC_InitStructure;
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;//配置连续转换模式
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;//配置数据对齐方式
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;//外部触发转换选择
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent ; //ADC工作模式
	ADC_InitStructure.ADC_NbrOfChannel = 1;//扫描模式下通道数目
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;//配置扫描模式
	ADC_Init(ADC1, &ADC_InitStructure);
	
	ADC_TempSensorVrefintCmd(ENABLE);
	
	//开启ADC
	ADC_Cmd(ADC1, ENABLE);
	
	//对ADC进行校准
	ADC_ResetCalibration(ADC1);//进行复位校准
    while(ADC_GetResetCalibrationStatus(ADC1)/*返回复位校准状态*/);//复位校准完成
    ADC_StartCalibration(ADC1);//开始校准
    while(ADC_GetCalibrationStatus(ADC1)/*返回校准状态*/);//校准完成
	
}
//读取转换后的数值
uint16_t AD_GetValue(void)
{
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);//触发转换
	while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);//获取标志位状态,等待转换完成
	return ADC_GetConversionValue(ADC1);//ADC获取转换值
}
