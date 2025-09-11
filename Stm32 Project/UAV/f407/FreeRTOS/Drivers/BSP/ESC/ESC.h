#ifndef __ESC_H
#define __ESC_H

#include "stm32f4xx_hal.h"
#include "./BSP/IMU/IMU.h"

// PWM输出结构体
typedef struct {
    TIM_HandleTypeDef *htim;      // 定时器句柄
    uint32_t channel;             // PWM通道
    uint16_t min_pulse;           // 最小脉冲宽度(us)
    uint16_t max_pulse;           // 最大脉冲宽度(us)
} PWM_Output;

// 四轴飞行器控制器结构体
typedef struct {
    PWM_Output motor1;            // 电机1
    PWM_Output motor2;            // 电机2
    PWM_Output motor3;            // 电机3
    PWM_Output motor4;            // 电机4
} Quadcopter_Controller;

// 全局变量声明
extern Quadcopter_Controller quadcopter;

// 函数声明
void PWM_Init(PWM_Output *pwm, TIM_HandleTypeDef *htim, uint32_t channel, uint16_t min_pulse, uint16_t max_pulse);
void PWM_Set(PWM_Output *pwm, float value);
void Quadcopter_Init(Quadcopter_Controller *quad,
                    TIM_HandleTypeDef *motor1_tim, uint32_t motor1_ch, uint16_t min_pulse, uint16_t max_pulse,
                    TIM_HandleTypeDef *motor2_tim, uint32_t motor2_ch, uint16_t min_pulse, uint16_t max_pulse,
                    TIM_HandleTypeDef *motor3_tim, uint32_t motor3_ch, uint16_t min_pulse, uint16_t max_pulse,
                    TIM_HandleTypeDef *motor4_tim, uint32_t motor4_ch, uint16_t min_pulse, uint16_t max_pulse);
void Quadcopter_Update(Quadcopter_Controller *quad, float roll_output, float pitch_output, float yaw_output, float throttle);
void Task_Quadcopter_Control(void *pvParameters);

#endif