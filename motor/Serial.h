#ifndef __SERIAL_H
#define __SERIAL_H

#include "stm32f10x.h"                  // Device header

#include <stdio.h>

void Serial_Init(void);
void Serial_SendByte(uint8_t Byte);
void Serial_SendArray(uint8_t *Array, uint8_t Length);
void Serial_SendString(char *String);
int fputc(int ch, FILE *f);
uint8_t Serial_GetRxFlag(void);
uint8_t Serial_GetRxData(void);//读取RxData里的字节

	
#endif 

