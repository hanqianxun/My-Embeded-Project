#ifndef __MPU9250_H
#define __MPU9250_H
#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "./BSP/IMU/IMU.h"

//#define MPU9250_SW

/* TASK_MPU9250 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define TASK_MPU9250_PRIO      2                   /* 任务优先级 */
#define TASK_MPU9250_STK_SIZE  128                 /* 任务堆栈大小 */
extern TaskHandle_t            Task_MPU9250_Task_Handler;  /* 任务句柄 */


typedef struct {
	int16_t ACCEL_XOUT;   //加速度计数据
	int16_t ACCEL_YOUT;
	int16_t ACCEL_ZOUT;
	
	int16_t GYRO_XOUT;    //陀螺仪数据
	int16_t GYRO_YOUT;
	int16_t GYRO_ZOUT;
	
	int16_t MAG_XOUT;    	// 磁力计数据
  int16_t MAG_YOUT;
  int16_t MAG_ZOUT;

}MPU9250_Data_Struct;

typedef struct {
	uint8_t ASAX;      		// 磁力计X轴校准参数
  uint8_t ASAY;      		// 磁力计Y轴校准参数
  uint8_t ASAZ;      		// 磁力计Z轴校准参数
} MPU9260_MAG_AXA;


#ifdef MPU9250_SW

void MPU9250_Init();
void MPU9250_WriteRegister(uint8_t Register_Address, uint8_t data);
uint8_t MPU9250_ReadRegister(uint8_t Register_Address);
uint8_t MPU9250_GetID();
void MPU9250_Getdata(MPU9250_Data_Struct *Datastruct);

#else


void MPU9250_Init_Hardware(void);
void MPU9250_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data, uint16_t size);
void MPU9250_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data, uint16_t size);
uint8_t MPU9250_GetID_Hardware(void);
void MPU9250_Getdata_Hardware(Sensor_Data *SData);
uint8_t MPU9250_SelfTest(void);
void MPU9250_Calibrate(void);
void Task_MPU9250(void *pvParameters);

#endif

#endif

