#include "ESC.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

// 全局变量
Quadcopter_Controller quadcopter;

// -------------------------- PWM初始化 --------------------------
void PWM_Init(PWM_Output *pwm, TIM_HandleTypeDef *htim, uint32_t channel, uint16_t min_pulse, uint16_t max_pulse) {
    pwm->htim = htim;
    pwm->channel = channel;
    pwm->min_pulse = min_pulse;
    pwm->max_pulse = max_pulse;
    
    // 启动PWM通道
    HAL_TIM_PWM_Start(htim, channel);
}

// -------------------------- 设置PWM输出 --------------------------
void PWM_Set(PWM_Output *pwm, float value) {
    // 将-1.0到1.0的值映射到最小和最大脉冲宽度
    uint16_t pulse_width = pwm->min_pulse + (uint16_t)((value + 1.0f) * 0.5f * (pwm->max_pulse - pwm->min_pulse));
    
    // 设置PWM占空比
    switch (pwm->channel) {
        case TIM_CHANNEL_1:
            pwm->htim->Instance->CCR1 = pulse_width;
            break;
        case TIM_CHANNEL_2:
            pwm->htim->Instance->CCR2 = pulse_width;
            break;
        case TIM_CHANNEL_3:
            pwm->htim->Instance->CCR3 = pulse_width;
            break;
        case TIM_CHANNEL_4:
            pwm->htim->Instance->CCR4 = pulse_width;
            break;
        default:
            break;
    }
}

// -------------------------- 四轴飞行器控制器初始化 --------------------------
void Quadcopter_Init(Quadcopter_Controller *quad,
                    TIM_HandleTypeDef *motor1_tim, uint32_t motor1_ch, uint16_t min_pulse1, uint16_t max_pulse1,
                    TIM_HandleTypeDef *motor2_tim, uint32_t motor2_ch, uint16_t min_pulse2, uint16_t max_pulse2,
                    TIM_HandleTypeDef *motor3_tim, uint32_t motor3_ch, uint16_t min_pulse3, uint16_t max_pulse3,
                    TIM_HandleTypeDef *motor4_tim, uint32_t motor4_ch, uint16_t min_pulse4, uint16_t max_pulse4) {
    
    // 初始化PWM输出
    PWM_Init(&quad->motor1, motor1_tim, motor1_ch, min_pulse1, max_pulse1);
    PWM_Init(&quad->motor2, motor2_tim, motor2_ch, min_pulse2, max_pulse2);
    PWM_Init(&quad->motor3, motor3_tim, motor3_ch, min_pulse3, max_pulse3);
    PWM_Init(&quad->motor4, motor4_tim, motor4_ch, min_pulse4, max_pulse4);
}

// -------------------------- 四轴飞行器控制更新 --------------------------
void Quadcopter_Update(Quadcopter_Controller *quad, float roll_output, float pitch_output, float yaw_output, float throttle) {
    // 计算电机输出（X型配置）
    float motor1 = throttle + roll_output + pitch_output + yaw_output;
    float motor2 = throttle - roll_output + pitch_output - yaw_output;
    float motor3 = throttle - roll_output - pitch_output + yaw_output;
    float motor4 = throttle + roll_output - pitch_output - yaw_output;
    
    // 限制电机输出在0.0到1.0之间
    motor1 = motor1 < 0.0f ? 0.0f : (motor1 > 1.0f ? 1.0f : motor1);
    motor2 = motor2 < 0.0f ? 0.0f : (motor2 > 1.0f ? 1.0f : motor2);
    motor3 = motor3 < 0.0f ? 0.0f : (motor3 > 1.0f ? 1.0f : motor3);
    motor4 = motor4 < 0.0f ? 0.0f : (motor4 > 1.0f ? 1.0f : motor4);
    
    // 设置PWM输出
    PWM_Set(&quad->motor1, motor1);
    PWM_Set(&quad->motor2, motor2);
    PWM_Set(&quad->motor3, motor3);
    PWM_Set(&quad->motor4, motor4);
}

// -------------------------- 主控制任务 --------------------------
void Task_Quadcopter_Control(void *pvParameters) {
    PID_Control_Data control_data;
    TickType_t prev_time = xTaskGetTickCount();
    const TickType_t loop_period = pdMS_TO_TICKS(10); // 10ms控制周期
    
    // 初始化四轴控制器
    Quadcopter_Init(&quadcopter, 
                   &htim1, TIM_CHANNEL_1, 1000, 2000,  // 电机1 PWM
                   &htim1, TIM_CHANNEL_2, 1000, 2000,  // 电机2 PWM
                   &htim1, TIM_CHANNEL_3, 1000, 2000,  // 电机3 PWM
                   &htim1, TIM_CHANNEL_4, 1000, 2000); // 电机4 PWM
    
    while (1) {
        // 从控制队列接收控制数据
        if (xQueueReceive(pid_control_queue, &control_data, portMAX_DELAY) == pdPASS) {
            // 四轴控制更新
            Quadcopter_Update(&quadcopter, 
                             control_data.roll_output, 
                             control_data.pitch_output, 
                             control_data.yaw_output, 
                             control_data.throttle);
        }
        
        // 等待下一个控制周期
        vTaskDelayUntil(&prev_time, loop_period);
    }
}