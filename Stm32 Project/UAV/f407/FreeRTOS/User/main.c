/**
 ****************************************************************************************************
 * @file        main.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.4
 * @date        2022-01-04
 * @brief       FreeRTOS 实验
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 探索者 F407开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */ 

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/KEY/key.h"
#include "./BSP/SRAM/sram.h"
#include "./MALLOC/malloc.h"
#include "FreeRTOS.h"
#include "task.h"

#include "./BSP/MPU9250/MPU9250.h"
#include "./BSP/ST480MC/ST480MC.h"
#include "./BSP/NRF24L01/NRF24L01.h"
#include "./BSP/BMP280/BMP280.h"
#include "./BSP/HW504/HW504.h"


/* START_TASK 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define START_TASK_PRIO 1                   /* 任务优先级 */
#define START_STK_SIZE  128                 /* 任务堆栈大小 */
TaskHandle_t            StartTask_Handler;  /* 任务句柄 */
void Start_Task(void *pvParameters);        /* 任务函数 */


int main(void)
{
    HAL_Init();  												/* 初始化HAL库 */
    sys_stm32_clock_init(336, 8, 2, 7); /* 设置时钟,168Mhz */
    delay_init(168);                    /* 延时初始化 */
    usart_init(115200);                 /* 串口初始化为115200 */
    led_init();                         /* 初始化LED */
    lcd_init();                         /* 初始化LCD */
    key_init();                         /* 初始化按键 */
    sram_init();                        /* SRAM初始化 */
    my_mem_init(SRAMIN);                /* 初始化内部SRAM内存池 */
    my_mem_init(SRAMEX);                /* 初始化外部SRAM内存池 */
    my_mem_init(SRAMCCM);               /* 初始化内部CCM内存池 */

	
		NRF24L01_Init();
    
    
		xTaskCreate((TaskFunction_t )Start_Task,            /* 任务函数 */
                (const char*    )"Start_Task",          /* 任务名称 */
                (uint16_t       )START_STK_SIZE,        /* 任务堆栈大小 */
                (void*          )NULL,                  /* 传入给任务函数的参数 */
                (UBaseType_t    )START_TASK_PRIO,       /* 任务优先级 */
                (TaskHandle_t*  )&StartTask_Handler);   /* 任务句柄 */
								
		vTaskStartScheduler();
}

void Start_Task(void *pvParameters)
{
		//进入临界区
		taskENTER_CRITICAL();
	
		//创建任务
		xTaskCreate((TaskFunction_t) Task_MPU9250,  
								(const char*) "Task_MPU9250",
								TASK_MPU9250_STK_SIZE,
								pvParameters,
								(UBaseType_t)TASK_MPU9250_PRIO,
								(TaskHandle_t*)&Task_MPU9250_Task_Handler
								);
//			xTaskCreate((TaskFunction_t) Task_BMP280,  
//								(const char*) "Task_BMP280",
//								TASK_BMP280_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_BMP280_PRIO,
//								(TaskHandle_t*)&Task_BMP280_Task_Handler
//								);

//		xTaskCreate((TaskFunction_t) Task_ST480MC, 
//								(const char*) "Task_ST480MC",
//								TASK_ST480MC_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_ST480MC_PRIO,
//								(TaskHandle_t*)&Task_ST480MC_Task_Handler
//								);
//			xTaskCreate((TaskFunction_t) Task_NRF24L01_Send, 
//								(const char*) "Task_NFR24L01_Send",
//								TASK_NRF24L01_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_NRF24L01_PRIO_SEND,
//								(TaskHandle_t*)&Task_NRF24L01_Send_Handler
//								);			
//			xTaskCreate((TaskFunction_t) Task_NRF24L01_Recv, 
//								(const char*) "Task_NFR24L01_Recv",
//								TASK_NRF24L01_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_NRF24L01_PRIO_RECV,
//								(TaskHandle_t*)&Task_NRF24L01_Recv_Handler
//								);	
//			xTaskCreate((TaskFunction_t) Task_NRF24L01_Event, 
//								(const char*) "Task_NFR24L01_Event",
//								TASK_NRF24L01_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_NRF24L01_PRIO_EVENT,
//								(TaskHandle_t*)&Task_NRF24L01_Event_Handler
//								);										
//			xTaskCreate((TaskFunction_t) Task_HW504, 
//								(const char*) "Task_HW504",
//								TASK_HW504_STK_SIZE,
//								pvParameters,
//								(UBaseType_t)TASK_HW504_PRIO,
//								(TaskHandle_t*)&Task_HW504_Task_Handler
//								);							
		
		//删除开始任务
		vTaskDelete(StartTask_Handler);
								
		//退出临界区
		taskEXIT_CRITICAL();
	
}



