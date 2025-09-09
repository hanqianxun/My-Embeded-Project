#ifndef __IMU_H
#define __IMU_H

#include "FreeRTOS.h"
#include "task.h"
#include "math.h"

// 添加M_PI定义（如果编译器没有提供）
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------- 传感器量程与单位转换系数 --------------------------
#define ACCEL_FS_16G            16.0f   // 加速度计量程±16g
#define ACCEL_LSB_16G           (2.0f * ACCEL_FS_16G / 65536.0f)  // 16g下LSB系数（g/LSB）
#define GYRO_FS_2000DPS         2000.0f // 陀螺仪量程±2000°/s
#define GYRO_LSB_2000DPS        (2.0f * GYRO_FS_2000DPS / 65536.0f)  // 2000DPS下LSB系数（°/s/LSB）
#define MAG_LSB                 (4912.0f / 65536.0f)  // 磁力计量程±4912uT（AK8963连续模式2），LSB系数（uT/LSB）
#define RAD2DEG                 (180.0f / M_PI)       // 弧度转角度
#define DEG2RAD                 (M_PI / 180.0f)       // 角度转弧度

// EKF状态与参数结构
typedef struct {
    // 1. EKF状态向量（6维：q0,q1,q2,q3,gx_bias,gy_bias,gz_bias）
    float q0;  // 四元数实部
    float q1;  // 四元数虚部（X轴）
    float q2;  // 四元数虚部（Y轴）
    float q3;  // 四元数虚部（Z轴）
    float gx_b; // 陀螺仪X轴零漂（°/s）
    float gy_b; // 陀螺仪Y轴零漂（°/s）
    float gz_b; // 陀螺仪Z轴零漂（°/s）

    // 2. 状态协方差矩阵P（7x7）：描述状态估计的不确定性
    float P[7][7];

    // 3. EKF参数（需根据实际场景调整）
    float Q_angle;    // 姿态过程噪声方差（建议0.001）
    float Q_gyro;     // 陀螺仪零漂过程噪声方差（建议0.003）
    float R_accel;    // 加速度计观测噪声方差（建议0.01）
    float R_mag;      // 磁力计观测噪声方差（建议0.05）

    // 4. 输出姿态角（欧拉角：俯仰/横滚/航向，单位°）
    float pitch;      // 俯仰角（向前为正）
    float roll;       // 横滚角（向右为正）
    float yaw;        // 航向角（顺时针为正，0°为正北）
} EKF_Struct;

// PID控制器结构体
typedef struct {
    float kp;           // 比例系数
    float ki;           // 积分系数
    float kd;           // 微分系数
    float integral;     // 积分项
    float prev_error;   // 上一次误差
    float output_limit; // 输出限制
} PID_Controller;

// 遥控指令结构体
typedef struct {
    float throttle;     // 油门指令 (0.0 - 1.0)
    float roll;         // 横滚指令 (-1.0 - 1.0)
    float pitch;        // 俯仰指令 (-1.0 - 1.0)
    float yaw;          // 偏航指令 (-1.0 - 1.0)
} Remote_Command;

// 传感器数据结构体
typedef struct {
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float mag_x, mag_y, mag_z;
		TickType_t timestamp;  // 数据采集时间（系统节拍数）
} Sensor_Data;

// 函数声明
void Quaternion_Normalize(EKF_Struct *ekf);
void EKF_Init(EKF_Struct *ekf);
void EKF_Predict(EKF_Struct *ekf, float gx, float gy, float gz, float dt);
void EKF_Update(EKF_Struct *ekf, float ax, float ay, float az, float mx, float my, float mz);
void PID_Init(PID_Controller *pid, float kp, float ki, float kd, float output_limit);
float PID_Calculate(PID_Controller *pid, float setpoint, float measured, float dt);

#endif