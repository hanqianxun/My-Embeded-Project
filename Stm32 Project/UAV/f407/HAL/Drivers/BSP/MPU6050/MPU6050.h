#ifndef __MPU6050_H
#define __MPU6050_H
#include "stm32f407xx.h"

//#define MYI2C_SW


typedef struct {
	int16_t ACCEL_XOUT;
	int16_t ACCEL_YOUT;
	int16_t ACCEL_ZOUT;
	
	int16_t GYRO_XOUT;
	int16_t GYRO_YOUT;
	int16_t GYRO_ZOUT;
}MPU6050_Data_Struct;


#ifdef MYI2C_SW

void MPU6050_Init();
void MPU6050_WriteRegister(uint8_t Register_Address, uint8_t data);
uint8_t MPU6050_ReadRegister(uint8_t Register_Address);
uint8_t MPU6050_GetID();
void MPU6050_Getdata(MPU6050_Data_Struct *Datastruct);

#else


void MPU6050_Init_Hardware();
void MPU6050_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data);
void MPU6050_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data);
uint8_t MPU6050_GetID_Hardware();
void MPU6050_Getdata_Hardware(MPU6050_Data_Struct *Datastruct);

#endif

#endif