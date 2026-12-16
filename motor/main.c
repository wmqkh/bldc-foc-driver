/*
 * AS5600 磁编码器测试（软件 I2C）
 * 接线：PB6 -> SCL，PB7 -> SDA，模块 VCC/GND 按丝印
 * 读 STATUS(0x0B)，再读 RAW ANGLE(0x0C/0x0D)
 * 有效条件：MD=1、ML=0、MH=0；角度 = Raw * 360 / 4096
 */
#include "stm32f10x.h"
#include "Delay.h"

#define AS5600_ADDR 0x36   //AS5600_ADDR 是 AS5600 的 7 位地址 0x36

#define SCL_HIGH()  GPIO_SetBits(GPIOB, GPIO_Pin_6)  //释放SCL
#define SCL_LOW()   GPIO_ResetBits(GPIOB, GPIO_Pin_6)//拉低SCL
#define SDA_HIGH()  GPIO_SetBits(GPIOB, GPIO_Pin_7)  //释放SDA
#define SDA_LOW()   GPIO_ResetBits(GPIOB, GPIO_Pin_7)//拉低SDA
#define SDA_READ()  GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7) //读取SDA电平 

volatile uint16_t AS5600_Raw = 0;
volatile uint8_t  AS5600_Status = 0;
volatile uint8_t  AS5600_Error = 0;
volatile uint32_t AS5600_Heartbeat = 0;

static void AS5600_I2C_Init(void)
{
	//通过软件实现GPIO模拟实现I2C协议通信
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    SCL_HIGH();                       //初始化SCL和SDA，默认高电平，保证能触发起始条件
    SDA_HIGH();
    Delay_ms(20);

    //9个SCL时钟+STOP，用于释放可能被从机拉低的SDA，恢复总线。
    {
        uint8_t i;
        for (i = 0; i < 9; i++)
        {
            SCL_LOW(); Delay_us(5);
            SCL_HIGH(); Delay_us(5);
        }
        SCL_LOW(); Delay_us(5);
        SDA_LOW(); Delay_us(5);
        SCL_HIGH(); Delay_us(5);
        SDA_HIGH(); Delay_us(5);     
    }
}

static void I2C_Start(void)   // 起始条件：SCL 高时 SDA 由高变低产生 START，然后拉低 SCL，准备发送数据
{
    SDA_HIGH();    //主机释放SDA确保处于高电平
    SCL_HIGH();    //主机释放SCL确保处于高电平
    Delay_us(5);    
    SDA_LOW();     //主机拉低SDA，触发起始条件
    Delay_us(5);
    SCL_LOW();      //主机拉低SCL，准备在 SCL 低电平期间发送数据位
    Delay_us(5);
}

static void I2C_Stop(void)//终止条件：SCL高电平期间，SDA从低电平切换到高电平

{
    SDA_LOW();      //先拉低SDA确保SDA处于低电平
    Delay_us(5);
    SCL_HIGH();     //主机释放SCL，准备产生停止条件
    Delay_us(5);
    SDA_HIGH();     //主机释放SDA，终止读写，从低电平切换到高电平，触发终止条件
    Delay_us(5);
}

/*发送一个字节：SCL低电平期间，主机将数据位依次放到SDA线上（高位先行），
然后释放SCL，从机将在SCL高电平期间读取数据位，所以SCL高电平期间SDA不允
许有数据变化，依次循环上述过程8次，即可发送一个字节*/
static uint8_t I2C_WriteByte(uint8_t data)  
{
    uint8_t i;
    uint8_t ack;
//发送
    for (i = 0; i < 8; i++)                  //重复八次写入一个字节 
    { 
        SCL_LOW();                           //主机拉低SCL
        if (data & 0x80) SDA_HIGH();         //判断data的最高位并写入SDA
        else SDA_LOW();     
        Delay_us(5);            
        SCL_HIGH();                          //释放SCL，从机读取数据
        Delay_us(5);
        data <<= 1;                          //data移位，次高位变为最高位
    }
/*接收应答：主机在发送完一个字节之后，在下一个时钟接收一位数据，判断从机是否应答，数据0表示应答，
数据1表示非应答（主机在接收之前，需要释放SDA）*/
    SCL_LOW();                               // 8个数据位已经发完，先把SCL拉低，准备第9个时钟
    SDA_HIGH();                              // 释放SDA，让从机可以在这一个时钟拉低它表示ACK
    Delay_us(5);                            
    SCL_HIGH();                              //释放SCL、第9个时钟开始；从机此时拉低SDA = ACK
    Delay_us(5);
    ack = (SDA_READ() == 0) ? 1 : 0;         // 如果SDA被拉低，说明从机收到数据并给出回应，如果没被拉低，默认从机没收到数据
    SCL_LOW();                               // 第9个时钟结束，拉低SCL，准备下一次传输
    Delay_us(5);
    return ack;
}

/*接收一个字节：SCL低电平期间，从机将数据位依次放到SDA线上（高位先行），然后主机释放SCL并在SCL高电平期间读取数据位，
所以SCL高电平期间SDA不允许有数据变化，依次循环上述过程8次，即可接收一个字节（主机在接收之前，需要释放SDA）*/

static uint8_t I2C_ReadByte(uint8_t send_ack)
{
    uint8_t i;                               
    uint8_t data = 0;                        //保存读到的字节，初始为0
//读取
    SDA_HIGH();                              //主机释放SDA，从机写入数据              
    for (i = 0; i < 8; i++)
    {
        SCL_HIGH();                          //主机释放SCL；SCL 高电平期间数据保持稳定
        Delay_us(5);
        data <<= 1;                          //data左移，空出最低位，准备接收新的数据位
        if (SDA_READ()) data |= 1;           //读取SDA：为1则把data最低位置1，为0则保持0
        SCL_LOW();                           //拉低SCL，结束当前位；从机准备输出下一个数据位
        Delay_us(5);
    }//重复8次读取1字节数据
//发送应答：主机在接收完一个字节之后，在下一个时钟发送一位数据，数据0表示应答，数据1表示非应答
    if (send_ack) SDA_LOW();                 //send_ack=1：主机拉低SDA → 第9位=0 → ACK
    else SDA_HIGH();                         //send_ack=0：主机释放SDA，表示非应答
    Delay_us(5);
    SCL_HIGH();                              //释放SCL，第9个时钟开始；从机在此采样应答位    
    Delay_us(5);
    SCL_LOW();                               //第9个时钟结束，拉低SCL
    Delay_us(5);
    SDA_HIGH();                              //释放SDA（若刚才发了ACK，这里必须松开），准备下一字节或STOP
    return data;                             //返回读取的字节
}

//从 AS5600 的指定寄存器 reg 开始，连续读出 len 个字节，并存入 buf。
static uint8_t AS5600_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    I2C_Start();                             //触发起始条件
    if (!I2C_WriteByte(AS5600_ADDR << 1))    //0x36<<1 = 0x6C：发送 7 位地址 + 写方向位(0)，然后接收 ACK
    {
        I2C_Stop();                          //若无应答则触发终止条件结束发送
        return 1;
    }
    if (!I2C_WriteByte(reg))                 //发送要读取的寄存器地址 reg，并接收 ACK
    {
        I2C_Stop();                          //若无应答则触发终止条件结束发送
        return 2;
    }
/*前两步实际上是写入操作的前两步，第一步表示要向从机写入数据，第二步写入需要的寄存器地址，便于我们从该地址读取数据*/
    I2C_Start();                             //触发起始条件
    if (!I2C_WriteByte((AS5600_ADDR << 1) | 1))   //(0x36 << 1) | 1 = 0x6D = 0110 1101  // 地址 0x36 + 读位 1，表示要向该从机读取字节并等待应答
    {
        I2C_Stop();                          //若无应答则触发终止条件，结束本次传输
        return 3;
    }

    for (i = 0; i < len; i++)                //连续读出 len 个字节，并存入 buf。
    {
        buf[i] = I2C_ReadByte(i != (uint8_t)(len - 1) ? 1 : 0);
    }

    I2C_Stop();                              //触发终止条件
    return 0;
}

int main(void)
{
    uint8_t status;
    uint8_t raw[2];
    uint8_t err;

    AS5600_I2C_Init();

    while (1)
    {
		//先问 AS5600“你现在磁场状态怎么样”，把回答存到 status，成功后再去读角度。
        err = AS5600_ReadBytes(0x0B, &status, 1); //从0x0B开始，连续读取1个字节，并存入status
        AS5600_Error = err;                       //记录本次读取的错误码
        if (!err)                                 //I2C 读取成功；磁场是否有效需另行检查 status
        {
            AS5600_Status = status;               //更新AS5600状态

            err = AS5600_ReadBytes(0x0C, raw, 2);
            AS5600_Error = err;                   //更新error情况
            if (!err)                             //如果无error
            {
                AS5600_Raw = ((uint16_t)(raw[0] & 0x0F) << 8) | raw[1];   //拼成 12 位原始角度（0..4095）
            }
        }

        AS5600_Heartbeat++;                       //心跳指示，便于判断是一直error还是程序卡死
        Delay_ms(100);
    }
}
