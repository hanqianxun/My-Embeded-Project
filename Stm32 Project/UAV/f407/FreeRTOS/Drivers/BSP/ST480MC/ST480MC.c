
#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "./BSP/ST480MC/ST480MC.h"
#include "./BSP/ST480MC/ST480MC_Register.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"

#define STM480MC_I2CX_CLK_ENABLE()				do { __HAL_RCC_I2C1_CLK_ENABLE(); }	while(0)
#define STM480MC_GPIO_PORT								GPIOB
#define STM480MC_SCL_GPIO_PIN						GPIO_PIN_8
#define STM480MC_SDA_GPIO_PIN						GPIO_PIN_9
#define STM480MC_GPIO_CLK_ENABLE()				do { __HAL_RCC_GPIOB_CLK_ENABLE(); } while(0)

IIC_PinConfigTypeDef ST480MC_SCLStruct;
IIC_PinConfigTypeDef ST480MC_SDAStruct;

TaskHandle_t            Task_ST480MC_Task_Handler;  /* 任务句柄 */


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

//根据说明手册发送顺序
//写+命令+读+状态
void STM480MC_Read_NBytes(uint8_t Addr, uint8_t Lenght, uint8_t *Buf)
{
	uint8_t i;
	
	MyI2C_Start(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	MyI2C_SendByte(ST480MC_Address_Write, &ST480MC_SCLStruct, &ST480MC_SDAStruct);
	MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	MyI2C_SendByte(Addr, &ST480MC_SCLStruct, &ST480MC_SDAStruct);
	MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	MyI2C_Start(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
		
	MyI2C_SendByte(ST480MC_Address_Read, &ST480MC_SCLStruct, &ST480MC_SDAStruct);
	MyI2C_Wait_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
	for(i = 0; i < Lenght; i++)
	{
		Buf[i] = MyI2C_RecvByte(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
		//一定要注意，接收一个字节后要回ack
		MyI2C_Ack(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	}
	
//	printf("status: %d\n", Buf[0]);
	
	MyI2C_Stop(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
}

uint8_t ST480MC_Get_Magdata(ST480MC_Data_Struct *Datastruct)
{
	uint8_t buf[9] = {0};
	
	STM480MC_Read_NBytes(ST480MC_SINGLE_MODE, 1, buf);
	
	delay_ms(20);
	
	STM480MC_Read_NBytes(ST480MC_READ_DATA, 9, buf);
	
	if (buf[0] & 0x10)
	{
		return buf[0];
	}
	else
	{
		//根据手册，返回顺序为温度、x、y、z
		Datastruct->TEMP = (((uint16_t)(buf[1] << 8 | buf[2])) - 46244) / 45.2f + 25;
		Datastruct->MAG_XOUT = (int16_t)(buf[3] << 8 | buf[4]);
		Datastruct->MAG_YOUT = (int16_t)(buf[5] << 8 | buf[6]);
		Datastruct->MAG_ZOUT = (int16_t)(buf[7] << 8 | buf[8]);

	}
	
	return 0;
	
}


void ST480MC_Init()
{
	ST480MC_SCLStruct.GPIO_Port = STM480MC_GPIO_PORT;
	ST480MC_SCLStruct.GPIO_Pin = STM480MC_SCL_GPIO_PIN;
	ST480MC_SDAStruct.GPIO_Port = STM480MC_GPIO_PORT;
	ST480MC_SDAStruct.GPIO_Pin = STM480MC_SDA_GPIO_PIN;
	
	MyI2C_Init(&ST480MC_SCLStruct, &ST480MC_SDAStruct);
	
}

void Task_ST480MC(void *pvParameters)
{
	ST480MC_Data_Struct Dstruct = {0};
	char buf[20] = {0};
	
	//软件I2C方式
	ST480MC_Init();
	
	vTaskDelay(20);
	
	//显示
	while(1){
		//获取传感数据
		ST480MC_Get_Magdata(&Dstruct);
		
		sprintf(buf, "Tempature: %2.1f C", Dstruct.TEMP);
		
		LCD_ShowSignedNum(10, 200, Dstruct.MAG_XOUT, 6, 32, RED);
		LCD_ShowSignedNum(10, 240, Dstruct.MAG_YOUT, 6, 32, RED);
		LCD_ShowSignedNum(10, 280, Dstruct.MAG_ZOUT, 6, 32, RED);
		//LCD_ShowSignedNum(10, 320, Dstruct.TEMP, 6, 32, RED);
		lcd_show_string(10, 320, 160, 16, 16, buf, RED);
		
		vTaskDelay(10);
	}
}



