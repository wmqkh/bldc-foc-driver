#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "AD.h"
#include "Serial.h"

uint16_t ADValue;

int main(void)
{

	AD_Init();
	Serial_Init();
	AD_GetValue(); // ADC_TempSensorVrefintCmd(ENABLE)这个函数执行后第一次转换不可信，丢弃
	
	float v;
    float t;
	
	while (1)
	{
		ADValue = AD_GetValue();
		v = ADValue * 3.3f / 4096.0f;
		t = (1.43f - v) / 0.0043f + 25.0f;
		printf("AD=%d, V=%.2fV, T=%.2fC\r\n", ADValue, v, t);
		Delay_ms(500);
	}
}
