# bldc-foc-driver

小白给自己的第一个长期项目，做一个电机驱动控制程序，备战春招
**基于 STM32 的无刷电机驱动与闭环控制**

- 硬件：三相桥驱动（IR2104S + N-MOS）+ 电流采样 + 栅极驱动 + 电源 + AS5600 磁编码器 + MCU 最小系统，自己画原理图、嘉立创打板、自己焊

- 软件：六步换相 → 正弦/SPWM →（有余力）FOC + 速度/位置闭环 + CAN/UART 通信 + Python 上位机

- 分两阶段降风险：**阶段一用现成开发板 + DRV8313 模块把算法跑通，阶段二再自画板打样**

- 第一步，建立自己的仓库——已完成





第三周

   磨磨蹭蹭终于开始，从零开始学stm32的标准库编程，目前写了最基本的四个led控制程序，已上传。

01 点亮LED 

用GPIO_Init(GPIOC,&GPIO_InitStructure)函数初始化，默认低电平

GPIO_ResetBits(GPIOC,GPIO_Pin_0) 设置io口输出低电平点亮led。



02 led闪烁

GPIO_Init初始化 

主循环反复用GPIO_WriteBit函数set和reset端口反转电平，每次翻转加入Delay_ms延时实现闪烁。



03流水灯

RCC_APB2PeriphClockCmd打开时钟

GPIO_Init初始化8个端口

GPIO_ResetBits设置第一个端口初始为低电平

GPIO_Write函数，同时掐灭当前led并点亮前一个led

Delay_ms延时达到流水灯效果



04按键控制

模块化编程思想封装函数

LED_Init初始化LED  设置LED_ON LED_OFF LED_Turn三个函数控制灯的亮灭及翻转

其中翻转通过GPIO_ReadOutputDataBit函数读取当前端口的输出实现，输出为0（低电平）则set为高电平，反之



Key_Init初始化开关

Key_GetNum函数通过GPIO_ReadInputDataBit读取两个开关的输入并返回，

LED_Turn再根据返回值控制两个灯的亮灭


