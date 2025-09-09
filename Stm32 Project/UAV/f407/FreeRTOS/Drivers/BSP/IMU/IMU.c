#include "./BSP/IMU/IMU.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

// 全局变量
EKF_Struct ekf;

// 消息队列句柄
QueueHandle_t sensor_data_queue;
QueueHandle_t remote_cmd_queue;

// -------------------------- 工具函数：四元数归一化 --------------------------
void Quaternion_Normalize(EKF_Struct *ekf) 
{
    float norm = sqrtf(ekf->q0*ekf->q0 + ekf->q1*ekf->q1 + ekf->q2*ekf->q2 + ekf->q3*ekf->q3);
    if (norm < 1e-6f) return;  // 避免除以零
    ekf->q0 /= norm;
    ekf->q1 /= norm;
    ekf->q2 /= norm;
    ekf->q3 /= norm;
}

// -------------------------- EKF初始化：初始化状态与协方差 --------------------------
void EKF_Init(EKF_Struct *ekf) 
{
    // 1. 初始化四元数（初始姿态：水平向前，无旋转）
    ekf->q0 = 1.0f;
    ekf->q1 = 0.0f;
    ekf->q2 = 0.0f;
    ekf->q3 = 0.0f;

    // 2. 初始化陀螺仪零漂（初始为0，后续EKF自动估计）
    ekf->gx_b = 0.0f;
    ekf->gy_b = 0.0f;
    ekf->gz_b = 0.0f;

    // 3. 初始化状态协方差矩阵P（对角元素为初始不确定性，非对角为0）
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            ekf->P[i][j] = (i == j) ? 0.01f : 0.0f;  // 初始不确定性设为0.01
        }
    }

    // 4. 初始化EKF噪声参数（根据实际调试调整）
    ekf->Q_angle = 0.001f;    // 姿态过程噪声（越小越信任模型）
    ekf->Q_gyro = 0.003f;     // 陀螺仪零漂过程噪声（越小越信任零漂稳定性）
    ekf->R_accel = 0.01f;     // 加速度计观测噪声（越小越信任加速度计）
    ekf->R_mag = 0.05f;       // 磁力计观测噪声（越小越信任磁力计）

    // 5. 初始化姿态角
    ekf->pitch = 0.0f;
    ekf->roll = 0.0f;
    ekf->yaw = 0.0f;
}

// -------------------------- EKF预测阶段：用陀螺仪更新姿态 --------------------------
// 参数：ekf-ekf结构体，gx/gy/gz-陀螺仪角速度（°/s），dt-采样时间间隔（s）
void EKF_Predict(EKF_Struct *ekf, float gx, float gy, float gz, float dt) {
    // 1. 补偿陀螺仪零漂（实际角速度 = 测量值 - 零漂）
    float gx_comp = (gx - ekf->gx_b) * DEG2RAD;  // 转换为弧度/s
    float gy_comp = (gy - ekf->gy_b) * DEG2RAD;
    float gz_comp = (gz - ekf->gz_b) * DEG2RAD;

    // 2. 四元数微分方程（预测下一时刻四元数）
    float q0_dot = 0.5f * (-ekf->q1*gx_comp - ekf->q2*gy_comp - ekf->q3*gz_comp);
    float q1_dot = 0.5f * (ekf->q0*gx_comp + ekf->q2*gz_comp - ekf->q3*gy_comp);
    float q2_dot = 0.5f * (ekf->q0*gy_comp + ekf->q3*gx_comp - ekf->q1*gz_comp);
    float q3_dot = 0.5f * (ekf->q0*gz_comp + ekf->q1*gy_comp - ekf->q2*gx_comp);

    // 3. 欧拉积分更新四元数（dt为采样间隔，需稳定）
    ekf->q0 += q0_dot * dt;
    ekf->q1 += q1_dot * dt;
    ekf->q2 += q2_dot * dt;
    ekf->q3 += q3_dot * dt;

    // 4. 四元数归一化（避免数值漂移）
    Quaternion_Normalize(ekf);

    // 5. 更新状态协方差矩阵P（过程噪声Q的影响）
    float Q[7][7] = {0};  // 过程噪声协方差矩阵
    Q[0][0] = ekf->Q_angle; Q[1][1] = ekf->Q_angle; Q[2][2] = ekf->Q_angle; Q[3][3] = ekf->Q_angle;
    Q[4][4] = ekf->Q_gyro;  Q[5][5] = ekf->Q_gyro;  Q[6][6] = ekf->Q_gyro;

    // P = P + Q（简化处理，完整EKF需计算雅可比矩阵，此处为工程实用简化）
    for (int i = 0; i < 7; i++) {
        ekf->P[i][i] += Q[i][i];
    }
}

// -------------------------- EKF更新阶段：融合加速度计+磁力计 --------------------------
// 参数：ekf-ekf结构体，ax/ay/az-加速度计数据（g），mx/my/mz-磁力计数据（uT）
void EKF_Update(EKF_Struct *ekf, float ax, float ay, float az, float mx, float my, float mz) {
    // -------------------------- 步骤1：预处理观测数据（归一化） --------------------------
    // 加速度计归一化（重力向量模长应为1g）
    float acc_norm = sqrtf(ax*ax + ay*ay + az*az);
    if (acc_norm < 0.1f) return;  // 避免剧烈运动时加速度计失效（模长过小）
    ax /= acc_norm; ay /= acc_norm; az /= acc_norm;

    // 磁力计归一化（磁场向量模长接近当地地磁场强度，此处简化为归一化）
    float mag_norm = sqrtf(mx*mx + my*my + mz*mz);
    if (mag_norm < 10.0f) return;  // 避免磁场干扰过大（模长过小）
    mx /= mag_norm; my /= mag_norm; mz /= mag_norm;

    // -------------------------- 步骤2：计算观测预测值（基于当前姿态） --------------------------
    // 2.1 加速度计观测预测（当前姿态下的理论重力向量）
    float acc_pred_x = 2.0f * (ekf->q1*ekf->q3 - ekf->q0*ekf->q2);
    float acc_pred_y = 2.0f * (ekf->q0*ekf->q1 + ekf->q2*ekf->q3);
    float acc_pred_z = ekf->q0*ekf->q0 - ekf->q1*ekf->q1 - ekf->q2*ekf->q2 + ekf->q3*ekf->q3;

    // 2.2 磁力计观测预测（当前姿态下的理论磁场向量，简化为水平磁场）
    float mag_pred_x = mx * (ekf->q0*ekf->q0 + ekf->q1*ekf->q1 - ekf->q2*ekf->q2 - ekf->q3*ekf->q3) 
                     + my * 2.0f * (ekf->q1*ekf->q2 - ekf->q0*ekf->q3) 
                     + mz * 2.0f * (ekf->q1*ekf->q3 + ekf->q0*ekf->q2);
    float mag_pred_y = mx * 2.0f * (ekf->q1*ekf->q2 + ekf->q0*ekf->q3) 
                     + my * (ekf->q0*ekf->q0 - ekf->q1*ekf->q1 + ekf->q2*ekf->q2 - ekf->q3*ekf->q3) 
                     + mz * 2.0f * (ekf->q2*ekf->q3 - ekf->q0*ekf->q1);
    
    // 归一化磁力计预测向量
    float mag_pred_norm = sqrtf(mag_pred_x*mag_pred_x + mag_pred_y*mag_pred_y);
    if (mag_pred_norm > 0.001f) {
        mag_pred_x /= mag_pred_norm;
        mag_pred_y /= mag_pred_norm;
    }

    // -------------------------- 步骤3：计算观测残差（实际观测 - 预测观测） --------------------------
    float acc_residual_x = ax - acc_pred_x;
    float acc_residual_y = ay - acc_pred_y;
    float acc_residual_z = az - acc_pred_z;
    
    float mag_residual_x = mx - mag_pred_x;
    float mag_residual_y = my - mag_pred_y;

    // -------------------------- 步骤4：计算卡尔曼增益（简化处理） --------------------------
    // 注意：这里简化处理，完整EKF需要计算雅可比矩阵和卡尔曼增益
    // 实际应用中应该实现完整的EKF更新步骤
    
    // -------------------------- 步骤5：更新状态（简化处理） --------------------------
    // 使用梯度下降法近似更新四元数（简化处理）
    float step_size = 0.01f;  // 学习率
    
    // 加速度计梯度
    float acc_grad_q0 = 2.0f * (ekf->q2*acc_pred_y - ekf->q3*acc_pred_x - ekf->q1*acc_pred_z);
    float acc_grad_q1 = 2.0f * (ekf->q3*acc_pred_y + ekf->q2*acc_pred_x - ekf->q0*acc_pred_z);
    float acc_grad_q2 = 2.0f * (ekf->q1*acc_pred_x - ekf->q0*acc_pred_y - ekf->q3*acc_pred_z);
    float acc_grad_q3 = 2.0f * (ekf->q0*acc_pred_x + ekf->q1*acc_pred_y - ekf->q2*acc_pred_z);
    
    // 磁力计梯度（简化处理）
    float mag_grad_q0 = 2.0f * (ekf->q2*mag_pred_y - ekf->q3*mag_pred_x);
    float mag_grad_q1 = 2.0f * (ekf->q3*mag_pred_y + ekf->q2*mag_pred_x);
    float mag_grad_q2 = 2.0f * (ekf->q1*mag_pred_x - ekf->q0*mag_pred_y);
    float mag_grad_q3 = 2.0f * (ekf->q0*mag_pred_x + ekf->q1*mag_pred_y);
    
    // 合并梯度（加速度计和磁力计）
    ekf->q0 += step_size * (acc_grad_q0 * acc_residual_z + mag_grad_q0 * mag_residual_x);
    ekf->q1 += step_size * (acc_grad_q1 * acc_residual_z + mag_grad_q1 * mag_residual_x);
    ekf->q2 += step_size * (acc_grad_q2 * acc_residual_z + mag_grad_q2 * mag_residual_x);
    ekf->q3 += step_size * (acc_grad_q3 * acc_residual_z + mag_grad_q3 * mag_residual_x);
    
    // 归一化四元数
    Quaternion_Normalize(ekf);
    
    // -------------------------- 步骤6：更新协方差矩阵（简化处理） --------------------------
    // 实际应用中应该实现完整的EKF协方差更新
    
    // -------------------------- 步骤7：计算欧拉角 --------------------------
    // 计算俯仰角（pitch）
    ekf->pitch = asinf(2.0f * (ekf->q0 * ekf->q2 - ekf->q1 * ekf->q3));
    
    // 计算横滚角（roll）
    ekf->roll = atan2f(2.0f * (ekf->q0 * ekf->q1 + ekf->q2 * ekf->q3), 
                      1.0f - 2.0f * (ekf->q1 * ekf->q1 + ekf->q2 * ekf->q2));
    
    // 计算偏航角（yaw）
    ekf->yaw = atan2f(2.0f * (ekf->q0 * ekf->q3 + ekf->q1 * ekf->q2), 
                     1.0f - 2.0f * (ekf->q2 * ekf->q2 + ekf->q3 * ekf->q3));
    
    // 转换为角度制
    ekf->pitch *= RAD2DEG;
    ekf->roll *= RAD2DEG;
    ekf->yaw *= RAD2DEG;
}

// -------------------------- PID控制器初始化 --------------------------
void PID_Init(PID_Controller *pid, float kp, float ki, float kd, float output_limit) {
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->output_limit = output_limit;
}

// -------------------------- PID计算 --------------------------
float PID_Calculate(PID_Controller *pid, float setpoint, float measured, float dt) {
    float error = setpoint - measured;
    
    // 比例项
    float proportional = pid->kp * error;
    
    // 积分项（带抗饱和）
    pid->integral += error * dt;
    if (pid->integral > pid->output_limit) pid->integral = pid->output_limit;
    if (pid->integral < -pid->output_limit) pid->integral = -pid->output_limit;
    float integral = pid->ki * pid->integral;
    
    // 微分项
    float derivative = pid->kd * (error - pid->prev_error) / dt;
    pid->prev_error = error;
    
    // 计算总输出
    float output = proportional + integral + derivative;
    
    // 限制输出范围
    if (output > pid->output_limit) output = pid->output_limit;
    if (output < -pid->output_limit) output = -pid->output_limit;
    
    return output;
}

