#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "BLDC.h"
#include "Commutation.h"

int main(void)
{
	
    BLDC_Init();             
    StepTimer_Init();         
    Commutation_Apply(0);     
	
	while (1)
	{
		
	}
}
