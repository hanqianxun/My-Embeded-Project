#ifndef __MYIIC_H
#define __MYIIC_H

#include "stm32f4xx_hal.h"

typedef struct {
    GPIO_TypeDef *GPIO_Port;
    uint16_t GPIO_Pin;
} IIC_PinConfigTypeDef;

void MyI2C_Init(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
void MyI2C_Write_SCL(IIC_PinConfigTypeDef *SCL_Config, GPIO_PinState PinState);
void MyI2C_Write_SDA(IIC_PinConfigTypeDef *SDA_Config, GPIO_PinState PinState);
GPIO_PinState MyI2C_Read_SDA(IIC_PinConfigTypeDef *SDA_Config);
void MyI2C_Delay(void);

void MyI2C_Start(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
void MyI2C_Stop(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
void MyI2C_Ack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
void MyI2C_Nack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
GPIO_PinState MyI2C_Wait_Ack(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);

void MyI2C_SendByte(uint8_t data, IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);
uint8_t MyI2C_RecvByte(IIC_PinConfigTypeDef *SCL_Config, IIC_PinConfigTypeDef *SDA_Config);

#endif    

