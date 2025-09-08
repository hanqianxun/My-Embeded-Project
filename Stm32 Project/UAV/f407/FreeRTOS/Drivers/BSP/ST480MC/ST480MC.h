#ifndef __ST480MC_H
#define __ST480MC_H
#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"

//#define MYI2C_SW


typedef struct {
	int16_t MAG_XOUT;
	int16_t MAG_YOUT;
	int16_t MAG_ZOUT;
	
	float TEMP;
}ST480MC_Data_Struct;


/* TASK_ST480MC 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define TASK_ST480MC_PRIO      3                   /* 任务优先级 */
#define TASK_ST480MC_STK_SIZE  128                 /* 任务堆栈大小 */
extern TaskHandle_t            Task_ST480MC_Task_Handler;  /* 任务句柄 */

#ifdef MYI2C_SW

void ST480MC_Init();
void ST480MC_WriteRegister(uint8_t Register_Address, uint8_t data);
uint8_t ST480MC_ReadRegister(uint8_t Register_Address);
uint8_t ST480MC_GetID();
void ST480MC_Getdata(ST480MC_Data_Struct *Datastruct);

#else


void ST480MC_Init_Hardware(void);
void ST480MC_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data);
void ST480MC_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data);
void ST480MC_Get_Magdata_Hardware(ST480MC_Data_Struct *Datastruct);
void Task_ST480MC(void *pvParameters);             /* 任务函数 */

#endif

#endif
