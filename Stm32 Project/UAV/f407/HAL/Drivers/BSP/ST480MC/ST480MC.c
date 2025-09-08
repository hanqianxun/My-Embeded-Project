
#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "./BSP/ST480MC/ST480MC.h"
#include "./BSP/ST480MC/ST480MC_Register.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"


//软件I2C
#ifdef MYI2C_SW
#define ST480MC_I2C_GPIO_PORT GPIOB
#define ST480MC_I2C_SCL_GPIO_PIN GPIO_PIN_8
#define ST480MC_I2C_SDA_GPIO_PIN GPIO_PIN_9

IIC_PinConfigTypeDef ST480MC_SCLStruct;
IIC_PinConfigTypeDef ST480MC_SDAStruct;


void ST480MC_WriteRegister(uint8_t Register_Address, uint8_t data)
{
	uint8_t ack;	
	
	MyI2C_Start(&ST480MC_SCLStruct, &ST480MC_SDAStruct); //I2C开始
	
	MyI2C_SendByte(ST480MC_Address_Write, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送带读写的从机地址
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_SendByte(Register_Address, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送写寄存器地址
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_SendByte(data, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送写内容
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_Stop(&ST480MC_SCLStruct, &ST480MC_SDAStruct); //I2C结束
}

uint8_t ST480MC_ReadRegister(uint8_t Register_Address)
{
	uint8_t data;
	uint8_t ack;
	
	MyI2C_Start(&ST480MC_SCLStruct, &ST480MC_SDAStruct); //I2C开始
	
	MyI2C_SendByte(ST480MC_Address_Write, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送带读写的从机地址
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	
	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	
	MyI2C_SendByte(Register_Address, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送写寄存器地址
	//等待ack
	
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	//因为一旦发送读寄存器后，主机立马变为接收时序，从机为发送时序，还来不及指定读的地址
	//因此先通过写指定寄存器，然后再重新启动，发送读寄存器命令即可。
	MyI2C_Start(&ST480MC_SCLStruct, &ST480MC_SDAStruct); //I2C开始
	
	MyI2C_SendByte(ST480MC_Address_Read, &ST480MC_SCLStruct, &ST480MC_SDAStruct); //发送带读写的从机地址
	//printf("SCL: 0x%02x", HAL_GPIO_ReadPin(ST480MC_SCLStruct.GPIO_Port, ST480MC_SCLStruct.GPIO_Pin));
	//等待ack
	ack = MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	data = MyI2C_RecvByte(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	MyI2C_Nack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	MyI2C_Stop(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	return data;
}

uint8_t ST480MC_GetID()
{
	return ST480MC_ReadRegister(ST480MC_WHO_AM_I);
}

void ST480MC_Getdata(ST480MC_Data_Struct *Datastruct)
{
	uint8_t DataH, DataL;								//定义数据高8位和低8位的变量
	
	//加速度
	DataH = ST480MC_ReadRegister(ST480MC_ACCEL_XOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_ACCEL_XOUT_L);
	Datastruct->ACCEL_XOUT = DataH << 8 | DataL;
	
	DataH = ST480MC_ReadRegister(ST480MC_ACCEL_YOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_ACCEL_YOUT_L);
	Datastruct->ACCEL_YOUT = DataH << 8 | DataL;
	
	DataH = ST480MC_ReadRegister(ST480MC_ACCEL_ZOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_ACCEL_ZOUT_L);
	Datastruct->ACCEL_ZOUT = DataH << 8 | DataL;
	
	
	//陀螺仪
	DataH = ST480MC_ReadRegister(ST480MC_GYRO_XOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_GYRO_XOUT_L);
	Datastruct->GYRO_XOUT = DataH << 8 | DataL;
	
	DataH = ST480MC_ReadRegister(ST480MC_GYRO_YOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_GYRO_YOUT_L);
	Datastruct->GYRO_YOUT = DataH << 8 | DataL;
	
	DataH = ST480MC_ReadRegister(ST480MC_GYRO_ZOUT_H);
	DataL = ST480MC_ReadRegister(ST480MC_GYRO_ZOUT_L);
	Datastruct->GYRO_ZOUT = DataH << 8 | DataL;
}


void ST480MC_Init()
{
	ST480MC_SCLStruct.GPIO_Port = ST480MC_I2C_GPIO_PORT;
	ST480MC_SCLStruct.GPIO_Pin = ST480MC_I2C_SCL_GPIO_PIN;
	ST480MC_SDAStruct.GPIO_Port = ST480MC_I2C_GPIO_PORT;
	ST480MC_SDAStruct.GPIO_Pin = ST480MC_I2C_SDA_GPIO_PIN;
	
	MyI2C_Init(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	delay_ms(100); // 等待ST480MC上电稳定
	
	/*ST480MC寄存器初始化，需要对照ST480MC手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
	ST480MC_WriteRegister(ST480MC_PWR_MGMT_1, 0x01);		//电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
	ST480MC_WriteRegister(ST480MC_PWR_MGMT_2, 0x00);		//电源管理寄存器2，保持默认值0，所有轴均不待机
	ST480MC_WriteRegister(ST480MC_SMPLRT_DIV, 0x09);		//采样率分频寄存器，配置采样率
	ST480MC_WriteRegister(ST480MC_CONFIG, 0x06);			//配置寄存器，配置DLPF
	ST480MC_WriteRegister(ST480MC_GYRO_CONFIG, 0x18);	//陀螺仪配置寄存器，选择满量程为±2000°/s
	ST480MC_WriteRegister(ST480MC_ACCEL_CONFIG, 0x18);	//加速度计配置寄存器，选择满量程为±16g
}

//硬件I2C
#else

I2C_HandleTypeDef I2C_InitStruct = {0};

#define MyI2C_I2CX_INT								I2C1
#define MyI2C_I2CX_CLK_ENABLE()				do { __HAL_RCC_I2C1_CLK_ENABLE(); }	while(0)
#define MyI2C_GPIO_PORT								GPIOB
#define MyI2C_SCL_GPIO_PIN						GPIO_PIN_6
#define MyI2C_SDA_GPIO_PIN						GPIO_PIN_7
#define MyI2C_GPIO_CLK_ENABLE()				do { __HAL_RCC_GPIOB_CLK_ENABLE(); } while(0)

void ST480MC_Init_Hardware()
{
	MyI2C_I2CX_CLK_ENABLE();
	MyI2C_GPIO_CLK_ENABLE();
	
	//GPIO Init
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	GPIO_InitStruct.Pin = MyI2C_SCL_GPIO_PIN | MyI2C_SDA_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
	
	HAL_GPIO_Init(MyI2C_GPIO_PORT, &GPIO_InitStruct);
	
	//I2C Init
	I2C_InitStruct.Instance = MyI2C_I2CX_INT;
	I2C_InitStruct.Devaddress = ST480MC_Address_7;
	I2C_InitStruct.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	I2C_InitStruct.Init.ClockSpeed = 100000;
	I2C_InitStruct.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	I2C_InitStruct.Init.DutyCycle = I2C_DUTYCYCLE_2;
	I2C_InitStruct.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	I2C_InitStruct.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	I2C_InitStruct.Init.OwnAddress1 = 0x00;
	I2C_InitStruct.Init.OwnAddress2 = 0;
	
	HAL_I2C_Init(&I2C_InitStruct);
	
	//ST480MC Init
	delay_ms(100); // 等待ST480MC上电稳定
	
	/*ST480MC寄存器初始化，需要对照ST480MC手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
	ST480MC_WriteRegister_Hardware(ST480MC_PWR_MGMT_1, 0x01);		//电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
	ST480MC_WriteRegister_Hardware(ST480MC_PWR_MGMT_2, 0x00);		//电源管理寄存器2，保持默认值0，所有轴均不待机
	ST480MC_WriteRegister_Hardware(ST480MC_SMPLRT_DIV, 0x09);		//采样率分频寄存器，配置采样率
	ST480MC_WriteRegister_Hardware(ST480MC_CONFIG, 0x06);			//配置寄存器，配置DLPF
	ST480MC_WriteRegister_Hardware(ST480MC_GYRO_CONFIG, 0x18);	//陀螺仪配置寄存器，选择满量程为±2000°/s
	ST480MC_WriteRegister_Hardware(ST480MC_ACCEL_CONFIG, 0x18);	//加速度计配置寄存器，选择满量程为±16g
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
	
}

void ST480MC_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data)
{
	HAL_StatusTypeDef status;
	
	status = HAL_I2C_Mem_Write(&I2C_InitStruct, ST480MC_Address_7, Register_Address, I2C_MEMADD_SIZE_8BIT, &data, 1, 10);
	if (status != HAL_OK)
	{
		// 错误处理
    //I2C_ErrorHandler(status);
	}
}


void ST480MC_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data)
{
	HAL_StatusTypeDef status;
	
	status = HAL_I2C_Mem_Read(&I2C_InitStruct, ST480MC_Address_7, Register_Address, I2C_MEMADD_SIZE_8BIT, data, 1, 10);
	if (status != HAL_OK)
	{
		// 错误处理
    //I2C_ErrorHandler(status);
	}
}

uint8_t ST480MC_GetID_Hardware()
{
	uint8_t id;
	
	ST480MC_ReadRegister_Hardware(ST480MC_WHO_AM_I, &id);
	
	return id;
}


void ST480MC_Getdata_Hardware(ST480MC_Data_Struct *Datastruct)
{
	uint8_t DataH, DataL;								//定义数据高8位和低8位的变量
	
	// 加速度
	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_XOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_XOUT_L, &DataL);
	Datastruct->ACCEL_XOUT = (DataH << 8) | DataL;

	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_YOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_YOUT_L, &DataL);
	Datastruct->ACCEL_YOUT = (DataH << 8) | DataL;

	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_ZOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_ACCEL_ZOUT_L, &DataL);
	Datastruct->ACCEL_ZOUT = (DataH << 8) | DataL;

	// 陀螺仪
	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_XOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_XOUT_L, &DataL);
	Datastruct->GYRO_XOUT = (DataH << 8) | DataL;

	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_YOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_YOUT_L, &DataL);
	Datastruct->GYRO_YOUT = (DataH << 8) | DataL;

	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_ZOUT_H, &DataH);
	ST480MC_ReadRegister_Hardware(ST480MC_GYRO_ZOUT_L, &DataL);
	Datastruct->GYRO_ZOUT = (DataH << 8) | DataL;
	
}


#endif
