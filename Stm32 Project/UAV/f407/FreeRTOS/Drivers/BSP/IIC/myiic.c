#include "./BSP/IIC/myiic.h"
#include "./SYSTEM/delay/delay.h"
#include "stdio.h"

#define I2C_TIMEOUT 1000 // 超时计数

void MyI2C_Init(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
		GPIO_InitTypeDef GPIO_Init_Struct = {0};
    
    // 配置SCL引脚
    GPIO_Init_Struct.Pin = SCL_Config->GPIO_Pin;
    GPIO_Init_Struct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_Init_Struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_Init_Struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(SCL_Config->GPIO_Port, &GPIO_Init_Struct);
    
    // 配置SDA引脚（复用相同配置）
    GPIO_Init_Struct.Pin = SDA_Config->GPIO_Pin;
    HAL_GPIO_Init(SDA_Config->GPIO_Port, &GPIO_Init_Struct);
		
		// 初始状态：释放总线
    HAL_GPIO_WritePin(SCL_Config->GPIO_Port, SCL_Config->GPIO_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SDA_Config->GPIO_Port, SDA_Config->GPIO_Pin, GPIO_PIN_SET);
}

void MyI2C_Write_SCL(IIC_PinConfigTypeDef *SCL_Config, GPIO_PinState PinState)
{
    HAL_GPIO_WritePin(SCL_Config->GPIO_Port, SCL_Config->GPIO_Pin, PinState);
    MyI2C_Delay();
}

void MyI2C_Write_SDA(IIC_PinConfigTypeDef *SDA_Config, GPIO_PinState PinState)
{
    HAL_GPIO_WritePin(SDA_Config->GPIO_Port, SDA_Config->GPIO_Pin, PinState);
    MyI2C_Delay();
}

GPIO_PinState MyI2C_Read_SDA(IIC_PinConfigTypeDef *SDA_Config)
{
    return HAL_GPIO_ReadPin(SDA_Config->GPIO_Port, SDA_Config->GPIO_Pin);
}

void MyI2C_Delay(void)
{
    delay_us(10);
}

void MyI2C_Start(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
    
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_RESET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);
}

void MyI2C_Stop(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_RESET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
    
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);
}

void MyI2C_Ack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_RESET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
    
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);
}

void MyI2C_Nack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
    
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);
}

GPIO_PinState MyI2C_Wait_Ack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
	 uint32_t timeout = I2C_TIMEOUT;
    
    // 关键步骤：释放SDA线（主机释放SDA）
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
    
    // 等待从机拉低SDA（ACK信号）
    while (timeout-- && MyI2C_Read_SDA(SDA_Config) != GPIO_PIN_RESET) {
        MyI2C_Delay();
    }
    
    MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);
    return (timeout == 0) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void MyI2C_SendByte(uint8_t data, IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        MyI2C_Write_SDA(SDA_Config, (data & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
        MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);
        data <<= 1;
    }
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET);  // 释放SDA线，准备接收ACK
}

uint8_t MyI2C_RecvByte(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config)
{
		uint8_t i, data = 0x00;
    
    // 释放SDA线（设置为输入模式）
    MyI2C_Write_SDA(SDA_Config, GPIO_PIN_SET); // 关键！释放SDA
    
    for (i = 0; i < 8; i++) {
				
				data <<= 1;
        MyI2C_Write_SCL(SCL_Config, GPIO_PIN_SET);
        
        // 在SCL高电平时读取SDA
        if (MyI2C_Read_SDA(SDA_Config) == GPIO_PIN_SET) {
            data |= 0x01;
        }

        
        MyI2C_Write_SCL(SCL_Config, GPIO_PIN_RESET);	
    }
		
    return data;
}   

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
	
}


