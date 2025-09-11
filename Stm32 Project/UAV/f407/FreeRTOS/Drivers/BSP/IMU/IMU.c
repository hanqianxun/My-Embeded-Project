#include "./BSP/IMU/IMU.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>
#include <math.h>

// 全局实例变量
EKF_Struct ekf;
Altitude_Estimate alt_est;
PID_Controller pid_roll;
PID_Controller pid_pitch;
PID_Controller pid_yaw;
PID_Controller pid_altitude;
PID_Controller pid_vel_z;

// 消息队列句柄
QueueHandle_t sensor_data_queue;
QueueHandle_t remote_cmd_queue;
QueueHandle_t baro_data_queue;
QueueHandle_t pid_control_queue;

// 控制状态变量
static Flight_Mode current_flight_mode = FLIGHT_MODE_STABILIZE;
static Remote_Command last_remote_cmd = {0};
static TickType_t last_remote_time = 0;
static const TickType_t REMOTE_TIMEOUT = pdMS_TO_TICKS(500); // 遥控信号超时时间(500ms)

// 内部函数声明
static float pressure_to_altitude(float pressure, float sea_level_pressure);
static void process_control(void);
static void send_control_data(float roll_out, float pitch_out, float yaw_out, float throttle);

// -------------------------- 四元数相关函数 --------------------------
void Quaternion_Normalize(EKF_Struct *ekf) {
    if (ekf == NULL) return;
    
    float norm = sqrtf(ekf->q0 * ekf->q0 + ekf->q1 * ekf->q1 +
                      ekf->q2 * ekf->q2 + ekf->q3 * ekf->q3);
    if (norm < 1e-6f) return;  // 避免除零
    
    ekf->q0 /= norm;
    ekf->q1 /= norm;
    ekf->q2 /= norm;
    ekf->q3 /= norm;
}

static void quaternion_to_rotation_matrix(float q0, float q1, float q2, float q3, float R[3][3]) {
    R[0][0] = 1.0f - 2.0f * (q2 * q2 + q3 * q3);
    R[0][1] = 2.0f * (q1 * q2 - q0 * q3);
    R[0][2] = 2.0f * (q1 * q3 + q0 * q2);
    
    R[1][0] = 2.0f * (q1 * q2 + q0 * q3);
    R[1][1] = 1.0f - 2.0f * (q1 * q1 + q3 * q3);
    R[1][2] = 2.0f * (q2 * q3 - q0 * q1);
    
    R[2][0] = 2.0f * (q1 * q3 - q0 * q2);
    R[2][1] = 2.0f * (q2 * q3 + q0 * q1);
    R[2][2] = 1.0f - 2.0f * (q1 * q1 + q2 * q2);
}

// -------------------------- EKF相关函数 --------------------------
void EKF_Init(EKF_Struct *ekf) {
    if (ekf == NULL) return;
    
    // 初始化四元数(初始姿态为水平)
    ekf->q0 = 1.0f;
    ekf->q1 = 0.0f;
    ekf->q2 = 0.0f;
    ekf->q3 = 0.0f;

    // 初始化陀螺仪零偏
    ekf->gx_b = 0.0f;
    ekf->gy_b = 0.0f;
    ekf->gz_b = 0.0f;

    // 初始化状态协方差矩阵
    memset(ekf->P, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        ekf->P[i][i] = 0.01f;  // 初始协方差值
    }

    // 初始化噪声参数
    ekf->Q_angle = 0.001f;
    ekf->Q_gyro = 0.003f;
    ekf->R_accel = 0.01f;
    ekf->R_mag = 0.05f;

    // 初始化姿态角
    ekf->pitch = 0.0f;
    ekf->roll = 0.0f;
    ekf->yaw = 0.0f;
}

// 矩阵运算辅助函数(7x7)
static void matrix_multiply_7x7(float A[7][7], float B[7][7], float C[7][7]) {
    memset(C, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 7; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 7; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

static void matrix_transpose_7x7(float A[7][7], float AT[7][7]) {
    memset(AT, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            AT[j][i] = A[i][j];
        }
    }
}

static void matrix_add_7x7(float A[7][7], float B[7][7], float C[7][7]) {
    memset(C, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            C[i][j] = A[i][j] + B[i][j];
        }
    }
}

static void matrix_subtract_7x7(float A[7][7], float B[7][7], float C[7][7]) {
    memset(C, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            C[i][j] = A[i][j] - B[i][j];
        }
    }
}

// 矩阵运算辅助函数(6x7与7x6)
static void matrix_multiply_6x7_7x6(float A[6][7], float B[7][6], float C[6][6]) {
    memset(C, 0, sizeof(float) * 6 * 6);
    for (int i = 0; i < 6; i++) {
        for (int k = 0; k < 7; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 6; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

static void matrix_multiply_7x7_7x6(float A[7][7], float B[7][6], float C[7][6]) {
    memset(C, 0, sizeof(float) * 7 * 6);
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 7; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 6; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

static void matrix_multiply_6x7_7x7(float A[6][7], float B[7][7], float C[6][7]) {
    memset(C, 0, sizeof(float) * 6 * 7);
    for (int i = 0; i < 6; i++) {
        for (int k = 0; k < 7; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 7; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

static void matrix_multiply_7x6_6x6(float A[7][6], float B[6][6], float C[7][6]) {
    memset(C, 0, sizeof(float) * 7 * 6);
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 6; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 6; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

static void matrix_multiply_7x6_6x1(float A[7][6], float B[6], float C[7]) {
    memset(C, 0, sizeof(float) * 7);
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 6; j++) {
            C[i] += A[i][j] * B[j];
        }
    }
}

static void matrix_multiply_7x6_6x7(float A[7][6], float B[6][7], float C[7][7]) {
    memset(C, 0, sizeof(float) * 7 * 7);
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 6; k++) {
            if (fabs(A[i][k]) < 1e-8f) continue;
            for (int j = 0; j < 7; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

// 矩阵运算辅助函数(6x6)
static void matrix_add_6x6(float A[6][6], float B[6][6], float C[6][6]) {
    memset(C, 0, sizeof(float) * 6 * 6);
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            C[i][j] = A[i][j] + B[i][j];
        }
    }
}

static void matrix_inverse_diag_6x6(float A[6][6], float A_inv[6][6]) {
    memset(A_inv, 0, sizeof(float) * 6 * 6);
    for (int i = 0; i < 6; i++) {
        if (fabs(A[i][i]) < 1e-8f) {
            A_inv[i][i] = 0.0f;  // 避免除零
        } else {
            A_inv[i][i] = 1.0f / A[i][i];
        }
    }
}

static void matrix_transpose_6x7(float A[6][7], float AT[7][6]) {
    memset(AT, 0, sizeof(float) * 7 * 6);
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 7; j++) {
            AT[j][i] = A[i][j];
        }
    }
}

void EKF_Predict(EKF_Struct *ekf, float gx, float gy, float gz, float dt) {
    if (ekf == NULL || dt <= 0) return;
    
    // 补偿零偏并转换为弧度
    float gx_comp = (gx - ekf->gx_b) * DEG2RAD;
    float gy_comp = (gy - ekf->gy_b) * DEG2RAD;
    float gz_comp = (gz - ekf->gz_b) * DEG2RAD;

    // 四元数微分
    float q0_dot = 0.5f * (-ekf->q1 * gx_comp - ekf->q2 * gy_comp - ekf->q3 * gz_comp);
    float q1_dot = 0.5f * (ekf->q0 * gx_comp + ekf->q2 * gz_comp - ekf->q3 * gy_comp);
    float q2_dot = 0.5f * (ekf->q0 * gy_comp + ekf->q3 * gx_comp - ekf->q1 * gz_comp);
    float q3_dot = 0.5f * (ekf->q0 * gz_comp + ekf->q1 * gy_comp - ekf->q2 * gx_comp);

    // 欧拉法更新四元数
    ekf->q0 += q0_dot * dt;
    ekf->q1 += q1_dot * dt;
    ekf->q2 += q2_dot * dt;
    ekf->q3 += q3_dot * dt;

    // 归一化四元数
    Quaternion_Normalize(ekf);

    // 构建状态转移矩阵F (7x7)
    float F[7][7] = {0};
    
    // 四元数部分的状态转移
    F[0][0] = 1.0f; F[0][1] = -0.5f * gx_comp * dt; F[0][2] = -0.5f * gy_comp * dt; F[0][3] = -0.5f * gz_comp * dt;
    F[1][0] = 0.5f * gx_comp * dt; F[1][1] = 1.0f; F[1][2] = 0.5f * gz_comp * dt; F[1][3] = -0.5f * gy_comp * dt;
    F[2][0] = 0.5f * gy_comp * dt; F[2][1] = -0.5f * gz_comp * dt; F[2][2] = 1.0f; F[2][3] = 0.5f * gx_comp * dt;
    F[3][0] = 0.5f * gz_comp * dt; F[3][1] = 0.5f * gy_comp * dt; F[3][2] = -0.5f * gx_comp * dt; F[3][3] = 1.0f;
    
    // 零偏部分的状态转移
    F[4][4] = 1.0f;
    F[5][5] = 1.0f;
    F[6][6] = 1.0f;

    // 构建过程噪声矩阵Q (7x7)
    float Q[7][7] = {0};
    Q[0][0] = Q[1][1] = Q[2][2] = Q[3][3] = ekf->Q_angle * dt;
    Q[4][4] = Q[5][5] = Q[6][6] = ekf->Q_gyro * dt;

    // 更新协方差矩阵: P = F * P * F^T + Q
    float F_T[7][7], temp1[7][7], temp2[7][7];
    matrix_transpose_7x7(F, F_T);
    matrix_multiply_7x7(F, ekf->P, temp1);
    matrix_multiply_7x7(temp1, F_T, temp2);
    matrix_add_7x7(temp2, Q, ekf->P);
}

void EKF_Update(EKF_Struct *ekf, float ax, float ay, float az, float mx, float my, float mz) {
    if (ekf == NULL) return;
    
    // 加速度归一化
    float acc_norm = sqrtf(ax * ax + ay * ay + az * az);
    if (acc_norm < 0.1f || acc_norm > 2.0f) return;  // 过滤无效加速度
    ax /= acc_norm;
    ay /= acc_norm;
    az /= acc_norm;

    // 磁力计归一化
    float mag_norm = sqrtf(mx * mx + my * my + mz * mz);
    if (mag_norm < 10.0f || mag_norm > 100.0f) return;  // 过滤无效磁场
    mx /= mag_norm;
    my /= mag_norm;
    mz /= mag_norm;

    // 从四元数计算旋转矩阵
    float R[3][3];
    quaternion_to_rotation_matrix(ekf->q0, ekf->q1, ekf->q2, ekf->q3, R);

    // 加速度预测值
    float acc_pred[3] = {
        2.0f * (ekf->q1 * ekf->q3 - ekf->q0 * ekf->q2),
        2.0f * (ekf->q0 * ekf->q1 + ekf->q2 * ekf->q3),
        ekf->q0 * ekf->q0 - ekf->q1 * ekf->q1 - ekf->q2 * ekf->q2 + ekf->q3 * ekf->q3
    };

    // 磁力计预测值
    float mag_nav[3] = {mx, my, mz};
    float mag_pred[3] = {
        R[0][0] * mag_nav[0] + R[0][1] * mag_nav[1] + R[0][2] * mag_nav[2],
        R[1][0] * mag_nav[0] + R[1][1] * mag_nav[1] + R[1][2] * mag_nav[2],
        R[2][0] * mag_nav[0] + R[2][1] * mag_nav[1] + R[2][2] * mag_nav[2]
    };

    // 测量值与预测值
    float z[6] = {ax, ay, az, mx, my, mz};
    float h[6] = {
        acc_pred[0], acc_pred[1], acc_pred[2],
        mag_pred[0], mag_pred[1], mag_pred[2]
    };

    // 构建观测矩阵H (6x7)
    float H[6][7] = {0};
    
    // 加速度观测模型偏导数
    H[0][0] = -2.0f * ekf->q2; H[0][1] = 2.0f * ekf->q3; H[0][2] = -2.0f * ekf->q0; H[0][3] = 2.0f * ekf->q1;
    H[1][0] = 2.0f * ekf->q1; H[1][1] = 2.0f * ekf->q0; H[1][2] = 2.0f * ekf->q3; H[1][3] = 2.0f * ekf->q2;
    H[2][0] = 2.0f * ekf->q0; H[2][1] = -2.0f * ekf->q1; H[2][2] = -2.0f * ekf->q2; H[2][3] = 2.0f * ekf->q3;
    
    // 磁力计观测模型偏导数
    H[3][0] = -2.0f * (ekf->q1 * mag_nav[2] - ekf->q2 * mag_nav[1]);
    H[3][1] = 2.0f * (ekf->q0 * mag_nav[2] + ekf->q3 * mag_nav[1]);
    H[3][2] = -2.0f * (ekf->q0 * mag_nav[1] - ekf->q3 * mag_nav[2]);
    H[3][3] = 2.0f * (ekf->q1 * mag_nav[1] + ekf->q2 * mag_nav[2]);
    
    H[4][0] = 2.0f * (ekf->q1 * mag_nav[0] - ekf->q3 * mag_nav[2]);
    H[4][1] = 2.0f * (ekf->q0 * mag_nav[0] - ekf->q2 * mag_nav[2]);
    H[4][2] = 2.0f * (ekf->q1 * mag_nav[2] + ekf->q3 * mag_nav[0]);
    H[4][3] = 2.0f * (ekf->q0 * mag_nav[2] - ekf->q2 * mag_nav[0]);
    
    H[5][0] = 2.0f * (ekf->q2 * mag_nav[0] - ekf->q1 * mag_nav[1]);
    H[5][1] = 2.0f * (ekf->q3 * mag_nav[0] - ekf->q0 * mag_nav[1]);
    H[5][2] = 2.0f * (ekf->q0 * mag_nav[0] - ekf->q3 * mag_nav[1]);
    H[5][3] = 2.0f * (ekf->q1 * mag_nav[0] - ekf->q2 * mag_nav[1]);

    // 构建观测噪声矩阵R (6x6)
    float R_matrix[6][6] = {0};
    for (int i = 0; i < 3; i++) R_matrix[i][i] = ekf->R_accel;
    for (int i = 3; i < 6; i++) R_matrix[i][i] = ekf->R_mag;

    // 计算卡尔曼增益
    float H_T[7][6], temp1[6][7], temp2[6][6], temp3[7][6];
    float S[6][6], S_inv[6][6], K[7][6];
    
    matrix_transpose_6x7(H, H_T);
    matrix_multiply_6x7_7x7(H, ekf->P, temp1);
    matrix_multiply_6x7_7x6(temp1, H_T, temp2);
    matrix_add_6x6(temp2, R_matrix, S);
    
    matrix_inverse_diag_6x6(S, S_inv);  // 对角矩阵求逆
    
    matrix_multiply_7x7_7x6(ekf->P, H_T, temp3);
    matrix_multiply_7x6_6x6(temp3, S_inv, K);
    
    // 计算残差并更新状态
    float y[6];
    for (int i = 0; i < 6; i++) {
        y[i] = z[i] - h[i];
    }
    
    float dx[7] = {0};
    matrix_multiply_7x6_6x1(K, y, dx);
    
    ekf->q0 += dx[0];
    ekf->q1 += dx[1];
    ekf->q2 += dx[2];
    ekf->q3 += dx[3];
    ekf->gx_b += dx[4];
    ekf->gy_b += dx[5];
    ekf->gz_b += dx[6];
    
    Quaternion_Normalize(ekf);  // 重新归一化
    
    // 更新协方差矩阵
    float I[7][7] = {0};
    for (int i = 0; i < 7; i++) I[i][i] = 1.0f;  // 单位矩阵
    
    float KH[7][7], I_KH[7][7], P_new[7][7];
    matrix_multiply_7x6_6x7(K, H, KH);
    matrix_subtract_7x7(I, KH, I_KH);
    matrix_multiply_7x7(I_KH, ekf->P, P_new);
    
    memcpy(ekf->P, P_new, sizeof(ekf->P));
    
    // 计算姿态角(转换为度)
    ekf->pitch = asinf(2.0f * (ekf->q0 * ekf->q2 - ekf->q1 * ekf->q3)) * RAD2DEG;
    ekf->roll = atan2f(2.0f * (ekf->q0 * ekf->q1 + ekf->q2 * ekf->q3), 
                      1.0f - 2.0f * (ekf->q1 * ekf->q1 + ekf->q2 * ekf->q2)) * RAD2DEG;
    ekf->yaw = atan2f(2.0f * (ekf->q0 * ekf->q3 + ekf->q1 * ekf->q2), 
                     1.0f - 2.0f * (ekf->q2 * ekf->q2 + ekf->q3 * ekf->q3)) * RAD2DEG;
}

// -------------------------- PID相关函数 --------------------------
void PID_Init(PID_Controller *pid, float kp, float ki, float kd, float output_limit) {
    if (pid == NULL) return;
    
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->output_limit = output_limit;
}

float PID_Calculate(PID_Controller *pid, float setpoint, float measured, float dt) {
    if (pid == NULL || dt <= 0) return 0.0f;
    
    float error = setpoint - measured;
    
    // 比例项
    float proportional = pid->kp * error;
    
    // 积分项(抗饱和)
    pid->integral += error * dt;
    float integral_limit = pid->output_limit / (pid->ki + 1e-8f);  // 避免除零
    if (pid->integral > integral_limit) {
        pid->integral = integral_limit;
    } else if (pid->integral < -integral_limit) {
        pid->integral = -integral_limit;
    }
    float integral = pid->ki * pid->integral;
    
    // 微分项
    float derivative = pid->kd * (error - pid->prev_error) / dt;
    pid->prev_error = error;
    
    // 输出限幅
    float output = proportional + integral + derivative;
    if (output > pid->output_limit) {
        output = pid->output_limit;
    } else if (output < -pid->output_limit) {
        output = -pid->output_limit;
    }
    
    return output;
}

// -------------------------- 高度估计相关函数 --------------------------
static float pressure_to_altitude(float pressure, float sea_level_pressure) {
    // 气压转高度公式: h = 44330 * (1 - (P/P0)^(1/5.255))
    return BARO_ALTITUDE_COEFF * (1.0f - powf(pressure / sea_level_pressure, 0.1903f));
}

void AltitudeEstimate_Init(Altitude_Estimate *est) {
    if (est == NULL) return;
    
    est->altitude = 0.0f;
    est->velocity_z = 0.0f;
    est->pressure = BARO_PRESSURE_SEA_LEVEL;
    est->ground_pressure = BARO_PRESSURE_SEA_LEVEL;
    
    // 初始化协方差矩阵
    memset(est->P, 0, sizeof(est->P));
    est->P[0][0] = 0.1f;  // 高度初始不确定度
    est->P[1][1] = 0.1f;  // 速度初始不确定度
    
    // 初始化噪声参数
    est->Q_alt = 0.01f;   // 高度过程噪声
    est->Q_vel = 0.01f;   // 速度过程噪声
    est->R_alt = 0.1f;    // 高度测量噪声
}

void AltitudeEstimate_Update(Altitude_Estimate *est, float baro_alt, float accel_z, float dt) {
    if (est == NULL || dt <= 0) return;
    
    // 1. 预测步骤
    // 从机体坐标系加速度转换到地球坐标系垂直加速度 (单位: m/s2)
    float accel_z_earth = (accel_z - 1.0f) * 9.81f;  // 减去重力加速度
    
    // 状态预测
    float alt_pred = est->altitude + est->velocity_z * dt;
    float vel_pred = est->velocity_z + accel_z_earth * dt;
    
    // 预测协方差矩阵
    float F[2][2] = {{1.0f, dt}, {0.0f, 1.0f}};
    float Q[2][2] = {{est->Q_alt, 0.0f}, {0.0f, est->Q_vel}};
    float P_pred[2][2];
    
    P_pred[0][0] = F[0][0] * F[0][0] * est->P[0][0] + F[0][1] * F[0][1] * est->P[1][1] + Q[0][0];
    P_pred[0][1] = F[0][0] * F[1][0] * est->P[0][0] + F[0][1] * F[1][1] * est->P[1][1];
    P_pred[1][0] = P_pred[0][1];
    P_pred[1][1] = F[1][0] * F[1][0] * est->P[0][0] + F[1][1] * F[1][1] * est->P[1][1] + Q[1][1];
    
    // 2. 更新步骤
    // 计算测量残差
    float y = baro_alt - alt_pred;
    
    // 计算卡尔曼增益
    float H[1][2] = {{1.0f, 0.0f}};
    float R = est->R_alt;
    float S = H[0][0] * P_pred[0][0] * H[0][0] + H[0][1] * P_pred[1][1] * H[0][1] + R;
    float K[2][1];
    
    K[0][0] = P_pred[0][0] * H[0][0] / S;
    K[1][0] = P_pred[1][0] * H[0][0] / S;
    
    // 更新状态
    est->altitude = alt_pred + K[0][0] * y;
    est->velocity_z = vel_pred + K[1][0] * y;
    
    // 更新协方差矩阵
    est->P[0][0] = (1.0f - K[0][0] * H[0][0]) * P_pred[0][0];
    est->P[0][1] = (1.0f - K[0][0] * H[0][0]) * P_pred[0][1];
    est->P[1][0] = est->P[0][1];
    est->P[1][1] = P_pred[1][1] - K[1][0] * H[0][1] * P_pred[1][1];
}

void SetGroundPressure(float pressure) {
    // 设置地面基准气压(用于计算相对高度)
    alt_est.ground_pressure = pressure;
}

// -------------------------- 控制计算函数 --------------------------
float CalculateThrottle(float base_throttle, float target_alt, float current_alt, 
                       float current_vel_z, float dt) {
    // 串级PID控制: 高度环 -> 速度环
    float target_vel_z = PID_Calculate(&pid_altitude, target_alt, current_alt, dt);
    float vel_correction = PID_Calculate(&pid_vel_z, target_vel_z, current_vel_z, dt);
    
    // 计算最终油门指令(限制在安全范围)
    float final_throttle = base_throttle + vel_correction / 1000.0f;  // 转换为0-1范围
    if (final_throttle < 0.1f) final_throttle = 0.1f;  // 最小油门限制
    if (final_throttle > 0.9f) final_throttle = 0.9f;  // 最大油门限制
    
    return final_throttle;
}

// -------------------------- 控制处理函数 --------------------------
static void process_control(void) {
    Sensor_Data sensor_data;
    Remote_Command remote_cmd;
    PID_Control_Data control_data;
    TickType_t current_time = xTaskGetTickCount();
    static TickType_t last_control_time = 0;
    
    // 计算时间间隔
    float dt = (current_time - last_control_time) * portTICK_PERIOD_MS / 1000.0f;
    if (dt <= 0 || dt > 0.1f) dt = 0.01f;  // 限制最大时间步为100ms
    last_control_time = current_time;
    
    // 检查遥控信号是否超时
    if ((current_time - last_remote_time) > REMOTE_TIMEOUT) {
        current_flight_mode = FLIGHT_MODE_EMERGENCY;  // 进入紧急模式
    } else {
        // 读取最新遥控指令
        if (xQueueReceive(remote_cmd_queue, &remote_cmd, 0) == pdTRUE) {
            last_remote_cmd = remote_cmd;
            last_remote_time = current_time;
            current_flight_mode = remote_cmd.flight_mode;  // 更新飞行模式
        }
    }
    
    // 读取传感器数据
    if (xQueueReceive(sensor_data_queue, &sensor_data, 0) != pdTRUE) {
        return;  // 无传感器数据则退出
    }
    
    // 更新EKF姿态估计
    EKF_Predict(&ekf, sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z, dt);
    EKF_Update(&ekf, sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z,
              sensor_data.mag_x, sensor_data.mag_y, sensor_data.mag_z);
    
    // 计算相对高度(相对于起飞点)
    float relative_alt = pressure_to_altitude(sensor_data.baro_pressure, alt_est.ground_pressure);
    // 更新高度估计
    AltitudeEstimate_Update(&alt_est, relative_alt, sensor_data.accel_z, dt);
    
    // 初始化控制输出
    float roll_output = 0.0f;
    float pitch_output = 0.0f;
    float yaw_output = 0.0f;
    float throttle = 0.0f;
    
    // 根据飞行模式计算控制量
    switch (current_flight_mode) {
        case FLIGHT_MODE_MANUAL:
            // 手动模式: 直接使用遥控指令
            roll_output = last_remote_cmd.roll * ROLL_LIMIT;
            pitch_output = last_remote_cmd.pitch * PITCH_LIMIT;
            yaw_output = last_remote_cmd.yaw * YAW_LIMIT;
            throttle = last_remote_cmd.throttle;
            break;
            
        case FLIGHT_MODE_STABILIZE:
            // 自稳模式: 保持姿态稳定
            roll_output = PID_Calculate(&pid_roll, last_remote_cmd.roll * 30.0f, ekf.roll, dt);  // 最大30度
            pitch_output = PID_Calculate(&pid_pitch, last_remote_cmd.pitch * 30.0f, ekf.pitch, dt);
            yaw_output = PID_Calculate(&pid_yaw, last_remote_cmd.yaw * 180.0f, ekf.yaw, dt);  // 最大180度
            throttle = last_remote_cmd.throttle;
            break;
            
        case FLIGHT_MODE_ALT_HOLD:
            // 定高模式: 保持高度稳定
            roll_output = PID_Calculate(&pid_roll, last_remote_cmd.roll * 30.0f, ekf.roll, dt);
            pitch_output = PID_Calculate(&pid_pitch, last_remote_cmd.pitch * 30.0f, ekf.pitch, dt);
            yaw_output = PID_Calculate(&pid_yaw, last_remote_cmd.yaw * 180.0f, ekf.yaw, dt);
            throttle = CalculateThrottle(HOVER_THROTTLE, last_remote_cmd.target_alt, 
                                        alt_est.altitude, alt_est.velocity_z, dt);
            break;
            
        case FLIGHT_MODE_LANDING:
            // 降落模式: 缓慢降低高度
            roll_output = PID_Calculate(&pid_roll, 0.0f, ekf.roll, dt);  // 保持水平
            pitch_output = PID_Calculate(&pid_pitch, 0.0f, ekf.pitch, dt);
            yaw_output = PID_Calculate(&pid_yaw, 0.0f, ekf.yaw, dt);  // 保持航向
            throttle = CalculateThrottle(HOVER_THROTTLE * 0.8f, 0.0f,  // 略低于悬停油门
                                        alt_est.altitude, alt_est.velocity_z, dt);
            break;
            
        case FLIGHT_MODE_EMERGENCY:
            // 紧急模式: 关闭电机
            roll_output = 0.0f;
            pitch_output = 0.0f;
            yaw_output = 0.0f;
            throttle = 0.0f;
            break;
    }
    
    // 发送控制数据
    send_control_data(roll_output, pitch_output, yaw_output, throttle);
}

static void send_control_data(float roll_out, float pitch_out, float yaw_out, float throttle) {
    PID_Control_Data data;
    data.roll_output = roll_out;
    data.pitch_output = pitch_out;
    data.yaw_output = yaw_out;
    data.throttle = throttle;
    data.flight_mode = current_flight_mode;
    data.timestamp = xTaskGetTickCount();
    
    // 发送到控制队列(非阻塞)
    xQueueSend(pid_control_queue, &data, 0);
}

// -------------------------- 系统初始化 --------------------------
void IMU_Init(void) {
    // 初始化EKF
    EKF_Init(&ekf);
    
    // 初始化高度估计
    AltitudeEstimate_Init(&alt_est);
    
    // 初始化PID控制器
    PID_Init(&pid_roll, ROLL_KP, ROLL_KI, ROLL_KD, ROLL_LIMIT);
    PID_Init(&pid_pitch, PITCH_KP, PITCH_KI, PITCH_KD, PITCH_LIMIT);
    PID_Init(&pid_yaw, YAW_KP, YAW_KI, YAW_KD, YAW_LIMIT);
    PID_Init(&pid_altitude, ALTITUDE_KP, ALTITUDE_KI, ALTITUDE_KD, ALTITUDE_LIMIT);
    PID_Init(&pid_vel_z, VEL_Z_KP, VEL_Z_KI, VEL_Z_KD, VEL_Z_LIMIT);
    
    // 创建消息队列
    sensor_data_queue = xQueueCreate(10, sizeof(Sensor_Data));
    remote_cmd_queue = xQueueCreate(10, sizeof(Remote_Command));
    baro_data_queue = xQueueCreate(10, sizeof(Baro_Data));
    pid_control_queue = xQueueCreate(10, sizeof(PID_Control_Data));
}

// -------------------------- 控制任务 --------------------------
void Control_Task(void *pvParameters) {
    IMU_Init();  // 初始化IMU相关组件
    
    while (1) {
        process_control();  // 处理控制逻辑
        vTaskDelay(pdMS_TO_TICKS(CONTROL_LOOP_PERIOD));  // 按照控制频率延时
    }
}