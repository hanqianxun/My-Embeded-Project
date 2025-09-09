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
                    float roll_kp, float roll_ki, float roll_kd,
                    float pitch_kp, float pitch_ki, float pitch_kd,
                    float yaw_kp, float yaw_ki, float yaw_kd,
                    TIM_HandleTypeDef *motor1_tim, uint32_t motor1_ch,
                    TIM_HandleTypeDef *motor2_tim, uint32_t motor2_ch,
                    TIM_HandleTypeDef *motor3_tim, uint32_t motor3_ch,
                    TIM_HandleTypeDef *motor4_tim, uint32_t motor4_ch,
                    uint16_t min_pulse, uint16_t max_pulse) {
    
    // 初始化PID控制器
    PID_Init(&quad->roll_pid, roll_kp, roll_ki, roll_kd, 1.0f);
    PID_Init(&quad->pitch_pid, pitch_kp, pitch_ki, pitch_kd, 1.0f);
    PID_Init(&quad->yaw_pid, yaw_kp, yaw_ki, yaw_kd, 1.0f);
    
    // 初始化PWM输出
    PWM_Init(&quad->motor1, motor1_tim, motor1_ch, min_pulse, max_pulse);
    PWM_Init(&quad->motor2, motor2_tim, motor2_ch, min_pulse, max_pulse);
    PWM_Init(&quad->motor3, motor3_tim, motor3_ch, min_pulse, max_pulse);
    PWM_Init(&quad->motor4, motor4_tim, motor4_ch, min_pulse, max_pulse);
}

// -------------------------- 四轴飞行器控制更新 --------------------------
void Quadcopter_Update(Quadcopter_Controller *quad, EKF_Struct *ekf, Remote_Command *cmd, float dt) {
    // 计算PID输出
    float roll_output = PID_Calculate(&quad->roll_pid, cmd->roll, ekf->roll, dt);
    float pitch_output = PID_Calculate(&quad->pitch_pid, cmd->pitch, ekf->pitch, dt);
    float yaw_output = PID_Calculate(&quad->yaw_pid, cmd->yaw, ekf->yaw, dt);
    
    // 计算电机输出（X型配置）
    float motor1 = cmd->throttle + roll_output + pitch_output + yaw_output;
    float motor2 = cmd->throttle - roll_output + pitch_output - yaw_output;
    float motor3 = cmd->throttle - roll_output - pitch_output + yaw_output;
    float motor4 = cmd->throttle + roll_output - pitch_output - yaw_output;
    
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
    Sensor_Data sensor_data;
    Remote_Command remote_cmd;
    EKF_Struct ekf;
    float dt = 0.01f; // 10ms控制周期
    
    // 初始化EKF
    EKF_Init(&ekf);
    
    // 初始化四轴控制器（PID参数需要根据实际调试调整）
    Quadcopter_Init(&quadcopter, 
                   0.8f, 0.2f, 0.1f,   // 横滚PID参数
                   0.8f, 0.2f, 0.1f,   // 俯仰PID参数
                   0.5f, 0.1f, 0.05f,  // 偏航PID参数
                   &htim1, TIM_CHANNEL_1,  // 电机1 PWM
                   &htim1, TIM_CHANNEL_2,  // 电机2 PWM
                   &htim1, TIM_CHANNEL_3,  // 电机3 PWM
                   &htim1, TIM_CHANNEL_4,  // 电机4 PWM
                   1000, 2000);           // PWM脉冲宽度范围（μs）
    
    TickType_t prev_time = xTaskGetTickCount();
    
    while (1) {
        // 从消息队列接收传感器数据
        if (xQueueReceive(sensor_data_queue, &sensor_data, 0) == pdPASS) {
            // EKF预测步骤
            EKF_Predict(&ekf, sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z, dt);
            
            // EKF更新步骤
            EKF_Update(&ekf, sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z, 
                      sensor_data.mag_x, sensor_data.mag_y, sensor_data.mag_z);
        }
        
        // 从消息队列接收遥控指令
        if (xQueueReceive(remote_cmd_queue, &remote_cmd, 0) == pdPASS) {
            // 四轴控制更新
            Quadcopter_Update(&quadcopter, &ekf, &remote_cmd, dt);
        }
        
        // 等待下一个控制周期
        vTaskDelayUntil(&prev_time, pdMS_TO_TICKS(dt * 1000));
    }
}