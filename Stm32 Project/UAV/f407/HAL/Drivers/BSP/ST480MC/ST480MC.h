#ifndef __ST480MC_H
#define __ST480MC_H
#include "stm32f407xx.h"

//#define MYI2C_SW


typedef struct {
	int16_t ACCEL_XOUT;
	int16_t ACCEL_YOUT;
	int16_t ACCEL_ZOUT;
	
	int16_t GYRO_XOUT;
	int16_t GYRO_YOUT;
	int16_t GYRO_ZOUT;
}ST480MC_Data_Struct;


#ifdef MYI2C_SW

void ST480MC_Init();
void ST480MC_WriteRegister(uint8_t Register_Address, uint8_t data);
uint8_t ST480MC_ReadRegister(uint8_t Register_Address);
uint8_t ST480MC_GetID();
void ST480MC_Getdata(ST480MC_Data_Struct *Datastruct);

#else


void ST480MC_Init_Hardware();
void ST480MC_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data);
void ST480MC_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data);
uint8_t ST480MC_GetID_Hardware();
void ST480MC_Getdata_Hardware(ST480MC_Data_Struct *Datastruct);

#endif

#endif