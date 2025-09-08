#ifndef __ESC_H
#define __ESC_H


// PWM输出结构体
typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;
    uint16_t min_pulse;
    uint16_t max_pulse;
} PWM_Output;

// 四轴飞行器控制结构体
typedef struct {
    PID_Controller roll_pid;
    PID_Controller pitch_pid;
    PID_Controller yaw_pid;
    PWM_Output motor1;
    PWM_Output motor2;
    PWM_Output motor3;
    PWM_Output motor4;
} Quadcopter_Controller;

#endif