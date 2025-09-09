#ifndef __MPU9250_REG_H
#define __MPU9250_REG_H

#define MPU9250_Address_7 0x68

// 协议要求7位地址
#define MPU9250_Address_8 (MPU9250_Address_7 << 1)
#define MPU9250_Address_Write  (MPU9250_Address_8 | 0x00) // 写
#define MPU9250_Address_Read   (MPU9250_Address_8 | 0x01) // 读

#define MPU9250_ID                 0x71

// 自检相关寄存器
#define MPU9250_SELF_TEST_X_GYRO   0x00
#define MPU9250_SELF_TEST_Y_GYRO   0x01
#define MPU9250_SELF_TEST_Z_GYRO   0x02
#define MPU9250_SELF_TEST_X_ACCEL  0x0D
#define MPU9250_SELF_TEST_Y_ACCEL  0x0E
#define MPU9250_SELF_TEST_Z_ACCEL  0x0F

#define MPU9250_SMPLRT_DIV         0x19
#define MPU9250_CONFIG             0x1A
#define MPU9250_GYRO_CONFIG        0x1B
#define MPU9250_ACCEL_CONFIG       0x1C

// 偏移寄存器（用于校准）
#define MPU9250_XG_OFFSET_H        0x13
#define MPU9250_XG_OFFSET_L        0x14
#define MPU9250_YG_OFFSET_H        0x15
#define MPU9250_YG_OFFSET_L        0x16
#define MPU9250_ZG_OFFSET_H        0x17
#define MPU9250_ZG_OFFSET_L        0x18

#define MPU9250_XA_OFFSET_H        0x77
#define MPU9250_XA_OFFSET_L        0x78
#define MPU9250_YA_OFFSET_H        0x7A
#define MPU9250_YA_OFFSET_L        0x7B
#define MPU9250_ZA_OFFSET_H        0x7D
#define MPU9250_ZA_OFFSET_L        0x7E

#define MPU9250_I2C_MST_CTRL       0x24    // I2C主模式控制（7.2节）
#define MPU9250_I2C_SLV0_ADDR      0x25    // 从设备0地址
#define MPU9250_I2C_SLV0_REG       0x26    // 从设备0寄存器地址
#define MPU9250_I2C_SLV0_CTRL      0x27    // 从设备0控制

// FIFO相关寄存器
#define MPU9250_FIFO_EN            0x23
#define MPU9250_FIFO_COUNTH        0x72
#define MPU9250_FIFO_COUNTL        0x73
#define MPU9250_FIFO_R_W           0x74

#define MPU9250_ACCEL_XOUT_H       0x3B
#define MPU9250_ACCEL_XOUT_L       0x3C
#define MPU9250_ACCEL_YOUT_H       0x3D
#define MPU9250_ACCEL_YOUT_L       0x3E
#define MPU9250_ACCEL_ZOUT_H       0x3F
#define MPU9250_ACCEL_ZOUT_L       0x40
#define MPU9250_TEMP_OUT_H         0x41
#define MPU9250_TEMP_OUT_L         0x42
#define MPU9250_GYRO_XOUT_H        0x43
#define MPU9250_GYRO_XOUT_L        0x44
#define MPU9250_GYRO_YOUT_H        0x45
#define MPU9250_GYRO_YOUT_L        0x46
#define MPU9250_GYRO_ZOUT_H        0x47
#define MPU9250_GYRO_ZOUT_L        0x48
#define MPU9250_EXT_SENS_DATA      0x49    // 外部传感器数据起始地址（磁力计数据存储于此）

#define MPU9250_I2C_SLV0_DO        0x63    // 磁力计数据寄存器
#define MPU9250_SIG_COND_RST       0x68    // 信号路径复位（4.31节）
#define MPU9250_USER_CTRL          0x6A    // 用户配置寄存器
#define MPU9250_PWR_MGMT_1         0x6B    // 电源管理1
#define MPU9250_PWR_MGMT_2         0x6C    // 电源管理2

#define MPU9250_WHO_AM_I           0x75    // WHO_AM_I寄存器地址，默认值0x71（4.38节）

// 集成磁力计AK8963寄存器（源自RM-MPU-9250A-00-v1.6.pdf 5节）
#define AK8963_WIA                 0x00    // 磁力计ID寄存器（默认0x48）
#define AK8963_ST2                 0x09    // 磁力计状态寄存器2（用于数据读取结束标志）
#define AK8963_CNTL1               0x0A    // 磁力计控制寄存器1
#define AK8963_ADDR                0x0C    // 磁力计I2C地址（4.11节）
#define AK8963_ASAX                0x10    // 磁力计X轴灵敏度校准参数
#define AK8963_ASAY                0x11    // 磁力计Y轴灵敏度校准参数
#define AK8963_ASAZ                0x12    // 磁力计Z轴灵敏度校准参数

#endif