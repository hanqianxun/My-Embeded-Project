#ifndef __HW504_H
#define __HW504_H

#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"

#define TASK_HW504_PRIO      2                   /* 任务优先级 */
#define TASK_HW504_STK_SIZE  128                 /* 任务堆栈大小 */
extern TaskHandle_t            Task_HW504_Task_Handler;  /* 任务句柄 */

// 摇杆模式定义
typedef enum {
    JOYSTICK_SLEEP,     // 休眠模式
    JOYSTICK_IDLE,      // 空闲模式
    JOYSTICK_ACTIVE     // 活动模式
} JoystickMode;


// 摇杆状态结构体
typedef struct {
    int16_t x;
    int16_t y;
    uint8_t button;
    uint8_t is_active;
    uint32_t last_activity;
} JoystickState;

// 双摇杆状态
typedef struct {
    JoystickState left;
    JoystickState right;
    JoystickMode current_mode;
} DualJoystickState;

// 函数声明
void HW504_Init(void);
void HW504_ProcessData(void);
void HW504_UpdateStateMachine(void);
void HW504_EnableADC(uint8_t enable);
void HW504_AdjustSamplingRate(JoystickMode mode);
void Task_HW504(void *pvParameters);

#endif