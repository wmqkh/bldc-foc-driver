# bldc-foc-driver



小白给自己的第一个长期项目，做一个电机驱动控制程序，备战春招

**基于 STM32 的无刷电机驱动与闭环控制**



- 硬件：三相桥驱动（IR2104S + N-MOS）+ 电流采样 + 栅极驱动 + 电源 + AS5600 磁编码器 + MCU 最小系统，自己画原理图、嘉立创打板、自己焊



- 软件：六步换相 → 正弦/SPWM →（有余力）FOC + 速度/位置闭环 + CAN/UART 通信 + Python 上位机



- 分两阶段降风险：**阶段一用现成开发板 + DRV8313 模块把算法跑通，阶段二再自画板打样**



- 第一步，建立自己的仓库——已完成



## 代码组织



仓库分两块，看的时候先分清：



| 目录 | 放什么 | 特点 |

|---|---|---|

| `examples/` | 一个例程一个目录，对应教程某一章 | 只保留"这一章要学的最小代码" |

| `common/` | 多个例程都要用的通用件 | 只放一份，避免每个例程复制一遍 |
| `motor/` | 项目主线：六步换相、串口调参、后面的 FOC/闭环 | 不是教程抄的，是自己写的工程 |



**关键一条：例程里出现的函数，不一定定义在例程目录里。**



只要某个函数被两个以上例程用到，它就会被移到 `common/`，例程里只留 `#include`。

所以看到 `Delay_ms()` 这类调用而目录里找不到定义，**去 `common/` 找——不是你漏看了文件，是我故意这么放的**。



当前的通用件：



| 通用件 | 路径 | 哪些例程在用 |

|---|---|---|

| `Delay_us` / `Delay_ms` / `Delay_s` | `common/Delay/` | `02_blink`、`03_water`、`04_key_led`、`05_timer` |



这张表以后会变长（串口打印、I2C 读写、PID 计算……），规则不变：



> **用两次以上 → 搬去 `common/`；只在一处用 → 留在原地。**



完整规则见 [docs/structure.md](docs/structure.md)。
**每一项的实测记录（读数/现象/踩过的坑）在 [docs/verification.md](docs/verification.md)。**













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



## 学习例程（00 → 09，对应江协教程的章节）



| 例程 | 一句话现象 |

|---|---|

| `00_printf_hello` | 串口打印 hello（fputc 重定向后 printf 走串口） |

| `01_led_on` | 上电后 LED 常亮 |

| `02_blink` | LED 500 ms 翻转一次，持续闪烁 |

| `03_water` | 8 个 LED 依次点亮，形成流水灯 |

| `04_key_led` | 按键 1 开灯、按键 2 关灯（模块化：LED.c / key.c） |

| `05_timer` | 定时器中断每 1 s 触发一次，计数在 OLED 上递增 |

| `06_pwm` | TIM3_CH1 输出 1 kHz、50% 占空比，LED 亮度可调 |

| `07_uart` | 串口发送：printf / SendString 打印到串口助手 |

| `08_serial_interrupt` | 串口中断接收：收一个字符回显一个；串口命令控制 PWM——发 `1` 全亮、`0` 全灭、`5` 半亮。**2026-12-09 上板实测**：发 5/1/0 回显 [5]/[1]/[0]，TIM3->CCR1 依次为 0x32/0x64/0x00（50/100/0），PA6 灯亮度肉眼看三档 |

| `09_adc` | ADC1 内部温度传感器（通道 16 + TSVREFE）：串口每 0.5 s 打印 AD 值、电压、温度；**2026-12-09 实测** AD=1739、V=1.40V、T=31.73℃ |




## 项目主线（`motor/`）

**从这一节开始不是教程例程了**，是自己写的电机控制程序。

| 文件 | 干什么 |
|---|---|
| `main.c` | 初始化顺序（BLDC_Init → Commutation_Apply(0) → StepTimer_Init → Serial_Init）+ 串口命令解析 |
| `BLDC.c` / `BLDC.h` | TIM1 六路互补 PWM：20 kHz、死区约 1 us、CH1/2/3 与 CH1N/2N/3N（PA8/9/10、PB13/14/15） |
| `Commutation.c` / `Commutation.h` | 6 行换相表 + Phase_Set() 三支（接正/接负/悬空）+ TIM2 10 ms 中断推进步骤 |
| `Serial.c` / `Serial.h` | USART2（PA2/PA3）9600 中断接收 + printf 重定向 |

**怎么跑**：串口接 PA2/PA3，9600，勾 Use MicroLIB；上电打印 `USART2 ok`，之后发 `1`/`5`/`0` 把占空比改成 50/25/0，发 `a`/`d` 把换相周期改成 5 ms/10 ms。

**2026-12-12 实测**：BDTR=0xAC48（MOE=1、DTG=72）、PSC=71、ARR=49、CCER 六态 0x041/0x401/0x410/0x014/0x104/0x140 全部命中；串口发 1/5/0 后 RAM 里 DUTY=0x32/0x19/0x00，a/d 后 TIM2->ARR=0x31/0x63。当前没有电机和驱动板，只验证到寄存器层。