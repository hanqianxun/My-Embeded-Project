#ifndef __ESC_H
#define __ESC_H

#include "stm32f4xx_hal.h"
#include "./BSP/IMU/IMU.h"

// PWM输出结构体
typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;
    uint16_t min_pulse;
    uint16_t max_pulse;
} PWM_Output;

// 四轴飞行器控制器结构体
typedef struct {
    PID_Controller roll_pid;
    PID_Controller pitch_pid;
    PID_Controller yaw_pid;
    PWM_Output motor1;
    PWM_Output motor2;
    PWM_Output motor3;
    PWM_Output motor4;
} Quadcopter_Controller;

// 函数声明
void PWM_Init(PWM_Output *pwm, TIM_HandleTypeDef *htim, uint32_t channel, uint16_t min_pulse, uint16_t max_pulse);
void PWM_Set(PWM_Output *pwm, float value);
void Quadcopter_Init(Quadcopter_Controller *quad, 
                    float roll_kp, float roll_ki, float roll_kd,
                    float pitch_kp, float pitch_ki, float pitch_kd,
                    float yaw_kp, float yaw_ki, float yaw_kd,
                    TIM_HandleTypeDef *motor1_tim, uint32_t motor1_ch,
                    TIM_HandleTypeDef *motor2_tim, uint32_t motor2_ch,
                    TIM_HandleTypeDef *motor3_tim, uint32_t motor3_ch,
                    TIM_HandleTypeDef *motor4_tim, uint32_t motor4_ch,
                    uint16_t min_pulse, uint16_t max_pulse);
void Quadcopter_Update(Quadcopter_Controller *quad, EKF_Struct *ekf, Remote_Command *cmd, float dt);

#endif