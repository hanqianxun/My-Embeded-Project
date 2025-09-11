#ifndef __IMU_H
#define __IMU_H

#include "FreeRTOS.h"
#include "task.h"
#include "math.h"
#include "queue.h"

// 如果系统未提供M_PI则定义
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------- 系统参数 --------------------------
#define CONTROL_LOOP_FREQ     100     // 控制环路频率(Hz)
#define CONTROL_LOOP_PERIOD   (1000 / CONTROL_LOOP_FREQ) // 控制环路周期(ms)

// 飞行模式定义
typedef enum {
    FLIGHT_MODE_MANUAL = 0,   // 手动模式
    FLIGHT_MODE_STABILIZE,    // 自稳模式
    FLIGHT_MODE_ALT_HOLD,     // 定高模式
    FLIGHT_MODE_LANDING,      // 降落模式
    FLIGHT_MODE_EMERGENCY     // 紧急模式
} Flight_Mode;

// -------------------------- PID参数定义 --------------------------
// 横滚角PID参数
#define ROLL_KP 2.5f
#define ROLL_KI 0.05f
#define ROLL_KD 0.8f
#define ROLL_LIMIT 500.0f

// 俯仰角PID参数
#define PITCH_KP 2.5f
#define PITCH_KI 0.05f
#define PITCH_KD 0.8f
#define PITCH_LIMIT 500.0f

// 偏航角PID参数
#define YAW_KP 3.0f
#define YAW_KI 0.1f
#define YAW_KD 0.5f
#define YAW_LIMIT 500.0f

// 高度PID参数(输出为速度指令)
#define ALTITUDE_KP 1.2f
#define ALTITUDE_KI 0.2f
#define ALTITUDE_KD 0.3f
#define ALTITUDE_LIMIT 1.0f  // 速度指令限制(m/s)

// 垂直速度PID参数(输出为电机输出)
#define VEL_Z_KP 8.0f
#define VEL_Z_KI 0.5f
#define VEL_Z_KD 0.2f
#define VEL_Z_LIMIT 800.0f   // 电机输出限制

// 悬停油门参数
#define HOVER_THROTTLE 0.5f  // 悬停基础油门(0-1范围)

// -------------------------- 传感器单位转换系数 --------------------------
#define ACCEL_FS_16G            16.0f   // 加速度计量程:16g
#define ACCEL_LSB_16G           (2.0f * ACCEL_FS_16G / 65536.0f)  // 16g下LSB系数(g/LSB)
#define GYRO_FS_2000DPS         2000.0f // 陀螺仪量程:2000度/s
#define GYRO_LSB_2000DPS        (2.0f * GYRO_FS_2000DPS / 65536.0f)  // 2000DPS下LSB系数(度/s/LSB)
#define MAG_LSB                 (4912.0f / 65536.0f)  // 磁计量程:4912uT, LSB系数(uT/LSB)
#define RAD2DEG                 (180.0f / M_PI)       // 弧度转角度
#define DEG2RAD                 (M_PI / 180.0f)       // 角度转弧度

// 气压高度计算参数
#define BARO_PRESSURE_SEA_LEVEL 101325.0f  // 海平面标准气压(Pa)
#define BARO_ALTITUDE_COEFF     44330.0f   // 气压高度公式系数

// EKF状态估计结构
typedef struct {
    // 四元数
    float q0;  // 四元数实部
    float q1;  // 四元数虚部(X轴)
    float q2;  // 四元数虚部(Y轴)
    float q3;  // 四元数虚部(Z轴)
    
    // 陀螺仪零偏
    float gx_b; // 陀螺仪X轴零偏(度/s)
    float gy_b; // 陀螺仪Y轴零偏(度/s)
    float gz_b; // 陀螺仪Z轴零偏(度/s)

    // 状态协方差矩阵P(7x7)
    float P[7][7];

    // EKF噪声
    float Q_angle;    // 动态模型角度噪声
    float Q_gyro;     // 陀螺仪零偏动态噪声
    float R_accel;    // 加速度计测量噪声
    float R_mag;      // 磁力计测量噪声

    // 姿态角(俯仰角、横滚角、偏航角)
    float pitch;      // 俯仰角(前俯为正)
    float roll;       // 横滚角(右倾为正)
    float yaw;        // 偏航角(顺时针为正)
} EKF_Struct;

// 高度估计结构
typedef struct {
    float altitude;       // 高度(m,相对起飞点)
    float velocity_z;     // 垂直速度(m/s,向上为正)
    float pressure;       // 气压(Pa)
    float ground_pressure;// 地面基准气压(Pa)
    
    // 高度滤波器参数
    float P[2][2];        // 状态协方差矩阵 [高度; 速度]
    float Q_alt;          // 高度过程噪声
    float Q_vel;          // 速度过程噪声
    float R_alt;          // 高度测量噪声
} Altitude_Estimate;

// PID控制器结构
typedef struct {
    float kp;           // 比例系数
    float ki;           // 积分系数
    float kd;           // 微分系数
    float integral;     // 积分项
    float prev_error;   // 上一次误差
    float output_limit; // 输出限制
} PID_Controller;

// 遥控指令结构
typedef struct {
    float throttle;     // 油门指令 (0.0 - 1.0)
    float roll;         // 横滚指令 (-1.0 - 1.0)
    float pitch;        // 俯仰指令 (-1.0 - 1.0)
    float yaw;          // 偏航指令 (-1.0 - 1.0)
    float target_alt;   // 目标高度 (m)
    Flight_Mode flight_mode; // 飞行模式
    TickType_t timestamp;  // 时间戳
} Remote_Command;

// 控制信息数据结构
typedef struct {
    float roll_output;    // 横滚输出
    float pitch_output;   // 俯仰输出
    float yaw_output;     // 偏航输出
    float throttle;       // 油门输出
    Flight_Mode flight_mode; // 当前飞行模式
    TickType_t timestamp; // 控制信息时间戳
} PID_Control_Data;

// 传感器数据结构
typedef struct {
    // IMU数据
    float accel_x, accel_y, accel_z;  // 加速度 (g)
    float gyro_x, gyro_y, gyro_z;     // 角速度 (度/s)
    float mag_x, mag_y, mag_z;        // 磁场强度 (uT)
    
    // 气压计数据
    float baro_pressure;  // 气压 (Pa)
    float baro_altitude;  // 气压高度 (m,相对海平面)
    
    TickType_t timestamp; // 时间戳
} Sensor_Data;

// 气压计数据队列元素结构
typedef struct {
    float pressure;      // 气压 (Pa)
    float altitude;      // 气压高度 (m)
    TickType_t timestamp;// 时间戳
} Baro_Data;

// 全局实例变量
extern EKF_Struct ekf;
extern Altitude_Estimate alt_est;
extern PID_Controller pid_roll;
extern PID_Controller pid_pitch;
extern PID_Controller pid_yaw;
extern PID_Controller pid_altitude;  // 高度环PID
extern PID_Controller pid_vel_z;     // 垂直速度环PID

// 消息队列句柄
extern QueueHandle_t sensor_data_queue;    // 传感器数据队列
extern QueueHandle_t remote_cmd_queue;     // 遥控指令队列
extern QueueHandle_t baro_data_queue;      // 气压计数据队列
extern QueueHandle_t pid_control_queue;    // PID控制结果队列

// 函数声明
// EKF相关
void Quaternion_Normalize(EKF_Struct *ekf);
void EKF_Init(EKF_Struct *ekf);
void EKF_Predict(EKF_Struct *ekf, float gx, float gy, float gz, float dt);
void EKF_Update(EKF_Struct *ekf, float ax, float ay, float az, float mx, float my, float mz);

// PID相关
void PID_Init(PID_Controller *pid, float kp, float ki, float kd, float output_limit);
float PID_Calculate(PID_Controller *pid, float setpoint, float measured, float dt);

// 高度估计相关
void AltitudeEstimate_Init(Altitude_Estimate *est);
void AltitudeEstimate_Update(Altitude_Estimate *est, float baro_alt, float accel_z, float dt);
void SetGroundPressure(float pressure);  // 设置地面基准气压

// 系统初始化
void IMU_Init(void);

// 控制计算
float CalculateThrottle(float base_throttle, float target_alt, float current_alt, 
                       float current_vel_z, float dt);

// 任务函数
void Control_Task(void *pvParameters);

#endif