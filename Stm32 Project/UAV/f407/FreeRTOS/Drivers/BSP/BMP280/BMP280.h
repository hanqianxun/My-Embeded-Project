#ifndef __BMP280_H
#define __BMP280_H

#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"

//#define BMP280_SW

/* TASK_BMP280 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define TASK_BMP280_PRIO      2                   /* 任务优先级 */
#define TASK_BMP280_STK_SIZE  128                 /* 任务堆栈大小 */
extern TaskHandle_t            Task_BMP280_Task_Handler;  /* 任务句柄 */


// 数据存储结构体
typedef struct {
    int32_t temperature;  // 温度值（单位：0.01°C）
    uint32_t pressure;    // 气压值（单位：Pa）
} BMP280_Data_Struct;

/**
 * @brief 硬件初始化（I2C和GPIO配置）
 */
void BMP280_Init_Hardware(void);

/**
 * @brief 向BMP280寄存器写入数据
 * @param reg 寄存器地址（例如：BMP280_CTRLMEAS_REG）
 * @param data 要写入的数据
 * @param size 数据长度（字节数）
 */
void BMP280_WriteRegister_Hardware(uint8_t reg, uint8_t data, uint16_t size);

/**
 * @brief 从BMP280寄存器读取数据
 * @param reg 寄存器地址（例如：BMP280_PRESSURE_MSB_REG）
 * @param data 存储读取数据的缓冲区
 * @param size 读取长度（字节数）
 */
void BMP280_ReadRegister_Hardware(uint8_t reg, uint8_t *data, uint16_t size);

/**
 * @brief 获取BMP280芯片ID（用于设备验证）
 * @return 芯片ID（BMP280固定为0x58）
 */
uint8_t BMP280_GetID_Hardware(void);

/**
 * @brief 温度数据补偿计算（根据校准参数）
 * @param adc_T 原始温度ADC数据（20位）
 * @return 补偿后的温度值（单位：0.01°C）
 */
int32_t BMP280_compensate_T(int32_t adc_T);

/**
 * @brief 气压数据补偿计算（依赖温度补偿结果）
 * @param adc_P 原始气压ADC数据（20位）
 * @return 补偿后的气压值（单位：Pa）
 */
uint32_t BMP280_compensate_P(int32_t adc_P);

/**
 * @brief 读取传感器原始数据并计算补偿后的值
 * @param data 存储温度和气压数据的结构体指针
 */
void BMP280_Getdata_Hardware(BMP280_Data_Struct *data);

/**
 * @brief BMP280数据采集任务（FreeRTOS任务函数）
 * @param pvParameters 任务参数（未使用时可设为NULL）
 */
void Task_BMP280(void *pvParameters);



#endif


