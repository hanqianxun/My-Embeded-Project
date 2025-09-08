#ifndef __NRF24L01_H
#define __NRF24L01_H
#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"

#define NRF24L01_SW

/* TASK_NRF24L01 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define TASK_NRF24L01_STK_SIZE  128                 /* 任务堆栈大小 */
#define TASK_NRF24L01_PRIO_SEND      2                   /* 任务优先级 */
extern TaskHandle_t            Task_NRF24L01_Send_Handler;  /* 任务句柄 */
#define TASK_NRF24L01_PRIO_RECV      2                   /* 任务优先级 */
extern TaskHandle_t            Task_NRF24L01_Recv_Handler;  /* 任务句柄 */
#define TASK_NRF24L01_PRIO_EVENT      2                   /* 任务优先级 */
extern TaskHandle_t 					Task_NRF24L01_Event_Handler;        // 事件任务句柄

typedef enum {
	NRF24L01_MODE_POWERDOWN = 0,
	NRF24L01_MODE_STANDBYI,
	NRF24L01_MODE_TX,
	NRF24L01_MODE_RX,
}NRF24L01_MODE_ENUM;

typedef enum {
	NRF24L01_TX_NONE = 0,		 //未开始
	NRF24L01_TX_TIMEOUT,    //超时
	NRF24L01_TX_ABNORMAL,   //异常
	NRF24L01_TX_MAXRETX,    //最大重发
	NRF24L01_TX_SUCCESS,    //成功
}NRF24L01_TX_STATUS;

typedef enum {
	NRF24L01_RX_NONE = 0,
	NRF24L01_RX_ABNORMAL,
	NRF24L01_RX_SUCCESS,
}NRF24L01_RX_STATUS;

void NRF24L01_Init(void);
void NRF24L01_Write_Register(uint8_t RegAddress, uint8_t *Data, uint8_t Count);
void NRF24L01_Read_Reigster(uint8_t RegAddress, uint8_t *Data, uint8_t Count);
void NRF24L01_Write_Payload(uint8_t *Data, uint8_t Count);
void NRF24L01_Read_Payload(uint8_t *Data, uint8_t Count);
void NRF24L01_Flush_Rx(void);
void NRF24L01_Flush_Tx(void);
uint8_t NRF24L01_Get_Status(void);
void NRF24L01_Mode_Change(NRF24L01_MODE_ENUM Mode);
uint8_t NRF24L01_RF_Recieve(uint8_t *Payload, uint8_t Count);
uint8_t NRF24L01_RF_Send(uint8_t *Data, uint8_t Count);
void Task_NRF24L01_Recv(void *pvParameters);
void Task_NRF24L01_Send(void *pvParameters);
void Task_NRF24L01_Event(void *pvParameters);

#endif
