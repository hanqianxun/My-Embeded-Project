#ifndef __HW504_H
#define __HW504_H

#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"

/* TASK_BMP280 任务 配置
 * 包括: 任务句柄 任务优先级 堆栈大小 创建任务
 */
#define TASK_HW504_PRIO      2                   /* 任务优先级 */
#define TASK_HW504_STK_SIZE  128                 /* 任务堆栈大小 */
extern TaskHandle_t            Task_HW504_Task_Handler;  /* 任务句柄 */


// 摇杆模式枚举
typedef enum {
    JOYSTICK_SLEEP,     // 休眠模式
    JOYSTICK_IDLE,      // 空闲模式
    JOYSTICK_ACTIVE     // 活动模式
} JoystickMode;


// 遥控指令结构体（预留）
typedef struct {
    float throttle;     // 油门指令 (0.0 - 1.0)
    float roll;         // 横滚指令 (-1.0 - 1.0)
    float pitch;        // 俯仰指令 (-1.0 - 1.0)
    float yaw;          // 偏航指令 (-1.0 - 1.0)
} Remote_Command;





// 函数声明
void HW504_Init_Hardware(void);
void HW504_ProcessData(void);
void HW504_UpdateStateMachine(void);
void HW504_EnableADC(uint8_t enable);
void HW504_AdjustSamplingRate(JoystickMode mode);
void Task_HW504(void *pvParameters);

#endif


