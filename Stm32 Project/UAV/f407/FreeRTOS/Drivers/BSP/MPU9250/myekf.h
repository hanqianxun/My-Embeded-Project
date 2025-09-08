#ifndef __MYEKF_H
#define __MYEKF_H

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




#endif

