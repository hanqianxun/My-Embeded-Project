#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "./BSP/MPU9250/MPU9250.h"
#include "./BSP/MPU9250/MPU9250_Register.h"
#include "./BSP/IMU/IMU.h"
#include "queue.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_tim.h"

// 软件I2C
#ifdef MPU9250_SW
#define MPU9250_I2C_GPIO_PORT GPIOB
#define MPU9250_I2C_SCL_GPIO_PIN GPIO_PIN_8
#define MPU9250_I2C_SDA_GPIO_PIN GPIO_PIN_9

IIC_PinConfigTypeDef MPU9250_SCLStruct;
IIC_PinConfigTypeDef MPU9250_SDAStruct;

void MPU9250_WriteRegister(uint8_t Register_Address, uint8_t data)
{
    uint8_t ack;    
    
    MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
    
    MyI2C_SendByte(MPU9250_Address_Write, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    //等待ack
    //printf("ack:0x%02x\r\n", ack);
    
    MyI2C_SendByte(Register_Address, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写寄存器地址
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    //等待ack
    //printf("ack:0x%02x\r\n", ack);
    
    MyI2C_SendByte(data, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写内容
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    //等待ack
    //printf("ack:0x%02x\r\n", ack);
    
    MyI2C_Stop(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C结束
}

uint8_t MPU9250_ReadRegister(uint8_t Register_Address)
{
    uint8_t data;
    uint8_t ack;
    
    MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
    
    MyI2C_SendByte(MPU9250_Address_Write, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    
    //等待ack
    printf("1ack:0x%02x\r\n", ack);
    
    MyI2C_SendByte(Register_Address, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写寄存器地址
    //等待ack
    
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    //等待ack
    printf("1ack:0x%02x\r\n", ack);
    
    //因为一旦发送读寄存器后，主机立马变为接收时序，从机为发送时序，还来不及指定读的地址
    //因此先通过写指定寄存器，然后再重新启动，发送读寄存器命令即可。
    MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
    
    MyI2C_SendByte(MPU9250_Address_Read, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
    //printf("SCL: 0x%02x", HAL_GPIO_ReadPin(MPU9250_SCLStruct.GPIO_Port, MPU9250_SCLStruct.GPIO_Pin));
    //等待ack
    ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);    //等待ack
    printf("1ack:0x%02x\r\n", ack);
    
    data = MyI2C_RecvByte(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
    
    MyI2C_Nack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
    
    MyI2C_Stop(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
    
    return data;
}

uint8_t MPU9250_GetID()
{
    return MPU9250_ReadRegister(MPU9250_WHO_AM_I);
}

void MPU9250_Getdata(MPU9250_Data_Struct *Datastruct)
{
    uint8_t DataH, DataL;                                //定义数据高8位和低8位的变量
    
    //加速度
    DataH = MPU9250_ReadRegister(MPU9250_ACCEL_XOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_ACCEL_XOUT_L);
    Datastruct->ACCEL_XOUT = DataH << 8 | DataL;
    
    DataH = MPU9250_ReadRegister(MPU9250_ACCEL_YOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_ACCEL_YOUT_L);
    Datastruct->ACCEL_YOUT = DataH << 8 | DataL;
    
    DataH = MPU9250_ReadRegister(MPU9250_ACCEL_ZOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_ACCEL_ZOUT_L);
    Datastruct->ACCEL_ZOUT = DataH << 8 | DataL;
    
    
    //陀螺仪
    DataH = MPU9250_ReadRegister(MPU9250_GYRO_XOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_GYRO_XOUT_L);
    Datastruct->GYRO_XOUT = DataH << 8 | DataL;
    
    DataH = MPU9250_ReadRegister(MPU9250_GYRO_YOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_GYRO_YOUT_L);
    Datastruct->GYRO_YOUT = DataH << 8 | DataL;
    
    DataH = MPU9250_ReadRegister(MPU9250_GYRO_ZOUT_H);
    DataL = MPU9250_ReadRegister(MPU9250_GYRO_ZOUT_L);
    Datastruct->GYRO_ZOUT = DataH << 8 | DataL;
}

void MPU9250_Init()
{
    MPU9250_SCLStruct.GPIO_Port = MPU9250_I2C_GPIO_PORT;
    MPU9250_SCLStruct.GPIO_Pin = MPU9250_I2C_SCL_GPIO_PIN;
    MPU9250_SDAStruct.GPIO_Port = MPU9250_I2C_GPIO_PORT;
    MPU9250_SDAStruct.GPIO_Pin = MPU9250_I2C_SDA_GPIO_PIN;
    
    MyI2C_Init(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
    delay_ms(100); // 等待MPU9250上电稳定
    
    /*MPU9250寄存器初始化，需要对照MPU9250手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
    MPU9250_WriteRegister(MPU9250_PWR_MGMT_1, 0x01);        //电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
    MPU9250_WriteRegister(MPU9250_PWR_MGMT_2, 0x00);        //电源管理寄存器2，保持默认值0，所有轴均不待机
    MPU9250_WriteRegister(MPU9250_SMPLRT_DIV, 0x09);        //采样率分频寄存器，配置采样率
    MPU9250_WriteRegister(MPU9250_CONFIG, 0x06);            //配置寄存器，配置DLPF
    MPU9250_WriteRegister(MPU9250_GYRO_CONFIG, 0x18);    //陀螺仪配置寄存器，选择满量程为±2000°/s
    MPU9250_WriteRegister(MPU9250_ACCEL_CONFIG, 0x18);    //加速度计配置寄存器，选择满量程为±16g
}

//硬件I2C
#else

static I2C_HandleTypeDef MPU9250_InitStruct = {0};
static uint8_t axa_data[3] = {0};

#define MPU9250_I2CX_INT                                I2C1
#define MPU9250_I2CX_CLK_ENABLE()                do { __HAL_RCC_I2C1_CLK_ENABLE(); }    while(0)
#define MPU9250_GPIO_PORT                                GPIOB
#define MPU9250_SCL_GPIO_PIN                        GPIO_PIN_6
#define MPU9250_SDA_GPIO_PIN                        GPIO_PIN_7
#define MPU9250_GPIO_CLK_ENABLE()                do { __HAL_RCC_GPIOB_CLK_ENABLE(); } while(0)

TaskHandle_t            Task_MPU9250_Task_Handler;  /* 任务句柄 */

//IMU 队列
extern QueueHandle_t sensor_data_queue;


void MPU9250_Init_Hardware(void)
{
    HAL_StatusTypeDef status;
    
    MPU9250_I2CX_CLK_ENABLE();
    MPU9250_GPIO_CLK_ENABLE();
    
    //GPIO Init
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    GPIO_InitStruct.Pin = MPU9250_SCL_GPIO_PIN | MPU9250_SDA_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    
    HAL_GPIO_Init(MPU9250_GPIO_PORT, &GPIO_InitStruct);
    
    //I2C Init
    MPU9250_InitStruct.Instance = MPU9250_I2CX_INT;
    MPU9250_InitStruct.Devaddress = MPU9250_Address_8;
    MPU9250_InitStruct.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    MPU9250_InitStruct.Init.ClockSpeed = 400000;
    MPU9250_InitStruct.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    MPU9250_InitStruct.Init.DutyCycle = I2C_DUTYCYCLE_2;
    MPU9250_InitStruct.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    MPU9250_InitStruct.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    MPU9250_InitStruct.Init.OwnAddress1 = 0x00;
    MPU9250_InitStruct.Init.OwnAddress2 = 0;
    
    status = HAL_I2C_Init(&MPU9250_InitStruct);
    //printf("hal_i2c_init status： %d\n", status);
    
    //MPU9250 Init
    vTaskDelay(10); // 等待MPU9250上电稳定
    
    //上电后先自检
    uint8_t test = MPU9250_SelfTest();
    printf("self test: %d\n", test);
    
    //再校验，将0漂写入offset寄存器
    MPU9250_Calibrate();
    
    //开始配置寄存器
    MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_1, 0x01, 1);        //电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
    MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_2, 0x00, 1);        //电源管理寄存器2，保持默认值0，所有轴均不待机
    MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x09, 1);        //采样率分频寄存器，配置采样率
    MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x06, 1);            //配置寄存器，配置DLPF
    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0x18, 1);    //陀螺仪配置寄存器，选择满量程为±2000°/s
    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0x18, 1);    //加速度计配置寄存器，选择满量程为±16g
    
    
    // 使能I2C主模式（USER_CTRL寄存器0x6A，bit5=1） & 配置I2C主时钟为400kHz（I2C_MST_CLK=0x0D，参考文档表4）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_MST_CTRL, 0x0D, 1);
    MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x20, 1);

    // 步骤1：配置SLV0为写模式，使磁力计进入Fuse ROM模式（读取校准参数）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR & 0x7F, 1); // bit7为读写位，磁力计写地址（0x0C | 0x00）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x0A, 1); // 磁力计CNTL1寄存器（0x0A）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_DO, 0x0F, 1); // 写入0x0F（进入Fuse模式）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x81, 1); // 使能SLV0，写入1字节
    vTaskDelay(100); // 等待模式切换（文档要求）

    // 步骤2：配置SLV0为读模式，读取校准参数（ASAX~ASAZ，0x10-0x12）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR | 0x80, 1); // 
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x10, 1); // 从ASAX（0x10）开始读
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x83, 1); // 使能SLV0，读取3字节
    vTaskDelay(100);  
    
    // 从MPU的EXT_SENS_DATA寄存器（0x49）读取校准参数
    MPU9250_ReadRegister_Hardware(MPU9250_EXT_SENS_DATA, axa_data, 3); 

    // 步骤3：配置SLV0为写模式，设置磁力计为连续测量模式2（16位输出）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR & 0x7F, 1); // 
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x0A, 1); // 磁力计CNTL1寄存器（0x0A）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_DO, 0x16, 1); // 写入0x16（连续模式2，16位）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x81, 1); // 使能SLV0，写入1字节
    vTaskDelay(100);  
    
        // 步骤4：重新配置SLV0为读模式，读取磁力计数据（HXL~HZH，0x03-0x08）
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR | 0x80, 1); 
    // 从HXL（0x03）开始读
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x03, 1); 
    // 使能SLV0，读取7字节,因为连续模式，要求必须读一次st2，否则不再更新
    MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x87, 1); 
    
    // 初始化EKF
    //EKF_Init(&ekf);
    
    // 初始化四轴控制器（PID参数需要根据实际调试调整）
    // 注意：您需要根据您的硬件配置修改定时器和通道参数
//    Quadcopter_Init(&quadcopter, 
//                   0.8f, 0.2f, 0.1f,   // 横滚PID参数
//                   0.8f, 0.2f, 0.1f,   // 俯仰PID参数
//                   0.5f, 0.1f, 0.05f,  // 偏航PID参数
//                   &htim1, TIM_CHANNEL_1,  // 电机1 PWM
//                   &htim1, TIM_CHANNEL_2,  // 电机2 PWM
//                   &htim1, TIM_CHANNEL_3,  // 电机3 PWM
//                   &htim1, TIM_CHANNEL_4,  // 电机4 PWM
//                   1000, 2000);           // PWM脉冲宽度范围（μs）
}


void MPU9250_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data, uint16_t size)
{
    HAL_StatusTypeDef status;
    
    status = HAL_I2C_Mem_Write(&MPU9250_InitStruct, MPU9250_Address_8, Register_Address, I2C_MEMADD_SIZE_8BIT, &data, size, 100);
    if (status != HAL_OK)
    {
        // 错误处理
        printf("write error %d\n", status);
    //I2C_ErrorHandler(status);
    }
}


void MPU9250_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status;
    
    status = HAL_I2C_Mem_Read(&MPU9250_InitStruct, MPU9250_Address_8, Register_Address, I2C_MEMADD_SIZE_8BIT, data, size, 100);
    if (status != HAL_OK)
    {
        // 错误处理
        printf("read error %d\n", status);
    //I2C_ErrorHandler(status);
    }
}

uint8_t MPU9250_GetID_Hardware(void)
{
    uint8_t id = 0;
    
    MPU9250_ReadRegister_Hardware(MPU9250_WHO_AM_I, &id, 1);
    
    return id;
}

// MPU9250自检函数
uint8_t MPU9250_SelfTest(void)
{
    uint8_t self_test_result = 0;
    uint8_t self_test_data[6] = {0};
    uint8_t factory_trim[6] = {0};
    float factory_trim_coeff[3] = {0};
    float response[3] = {0};
    float deviation[3] = {0};
    
    // 保存当前配置
    uint8_t gyro_config, accel_config;
    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_CONFIG, &gyro_config, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_CONFIG, &accel_config, 1);
    
    // 1. 配置陀螺仪和加速度计为最大量程
    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0xE0, 1);  // 使能自检，±2000°/s
    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0xE0, 1); // 使能自检，±16g
    vTaskDelay(100); // 等待稳定
    
    // 2. 读取自检输出
    MPU9250_ReadRegister_Hardware(MPU9250_SELF_TEST_X_GYRO, self_test_data, 6);
    
    // 3. 恢复原始配置
    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, gyro_config, 1);
    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, accel_config, 1);
    vTaskDelay(100); // 等待稳定
    
    // 4. 计算工厂校准值
    factory_trim_coeff[0] = 25.0f * 131.0f * powf(1.046f, factory_trim[0] - 1.0f);
    factory_trim_coeff[1] = -25.0f * 131.0f * powf(1.046f, factory_trim[1] - 1.0f);
    factory_trim_coeff[2] = 25.0f * 131.0f * powf(1.046f, factory_trim[2] - 1.0f);
    
    // 5. 计算自检响应
    response[0] = (float)((self_test_data[0] & 0x1F) * 2);
    response[1] = (float)((self_test_data[1] & 0x1F) * 2);
    response[2] = (float)((self_test_data[2] & 0x1F) * 2);
    
    // 6. 计算偏差百分比
    deviation[0] = (response[0] - factory_trim_coeff[0]) / factory_trim_coeff[0] * 100.0f;
    deviation[1] = (response[1] - factory_trim_coeff[1]) / factory_trim_coeff[1] * 100.0f;
    deviation[2] = (response[2] - factory_trim_coeff[2]) / factory_trim_coeff[2] * 100.0f;
    
    // 7. 检查是否在允许范围内（±14%）
    if (fabsf(deviation[0]) <= 14.0f && 
        fabsf(deviation[1]) <= 14.0f && 
        fabsf(deviation[2]) <= 14.0f) {
        self_test_result = 1; // 自检通过
    }
    
    return self_test_result;
}

// MPU9250零漂校准函数
void MPU9250_Calibrate(void)
{
    int16_t accel_bias[3] = {0, 0, 0};
    int16_t gyro_bias[3] = {0, 0, 0};
    int32_t accel_temp[3] = {0, 0, 0};
    int32_t gyro_temp[3] = {0, 0, 0};
    uint8_t data[12];
    uint16_t packet_count, fifo_count;
    uint32_t samples = 500; // 采样次数
    
    // 1. 配置设备进行校准
    MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_1, 0x01, 1);  // 选择最佳时钟源
    MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x00, 1);  // 设置采样率为1kHz
    MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x00, 1);      // 禁用DLPF
    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0x18, 1); // ±2000dps
    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0x18, 1);// ±16g
    MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x40, 1);   // 启用FIFO
    MPU9250_WriteRegister_Hardware(MPU9250_FIFO_EN, 0x78, 1);     // 启用加速度计和陀螺仪FIFO
    vTaskDelay(50);
    
    // 2. 采集数据
    for (uint32_t i = 0; i < samples; i++) {
        vTaskDelay(2); // 等待2ms采集数据
        
        // 读取FIFO计数
        MPU9250_ReadRegister_Hardware(MPU9250_FIFO_COUNTH, data, 2);
        fifo_count = ((uint16_t)data[0] << 8) | data[1];
        
        // 读取FIFO数据包
        packet_count = fifo_count / 12;
        for (uint16_t j = 0; j < packet_count; j++) {
            MPU9250_ReadRegister_Hardware(MPU9250_FIFO_R_W, data, 12);
            
            // 累加加速度计数据
            accel_temp[0] += (int16_t)(((int16_t)data[0] << 8) | data[1]);
            accel_temp[1] += (int16_t)(((int16_t)data[2] << 8) | data[3]);
            accel_temp[2] += (int16_t)(((int16_t)data[4] << 8) | data[5]);
            
            // 累加陀螺仪数据
            gyro_temp[0] += (int16_t)(((int16_t)data[6] << 8) | data[7]);
            gyro_temp[1] += (int16_t)(((int16_t)data[8] << 8) | data[9]);
            gyro_temp[2] += (int16_t)(((int16_t)data[10] << 8) | data[11]);
        }
    }
    
    // 3. 计算平均值
    for (int i = 0; i < 3; i++) {
        accel_bias[i] = (int16_t)(accel_temp[i] / samples);
        gyro_bias[i] = (int16_t)(gyro_temp[i] / samples);
    }
    
    // 4. 移除重力对Z轴的影响（假设传感器水平放置）
    if (accel_bias[2] > 0) {
        accel_bias[2] -= (int16_t)(1.0f / 0.000488f); // 减去1g (±16g量程，灵敏度为0.000488f)
    } else {
        accel_bias[2] += (int16_t)(1.0f / 0.000488f);
    }
    
    // 5. 写入偏移寄存器
    uint8_t accel_bias_reg[6];
    accel_bias_reg[0] = (-accel_bias[0] / 4) & 0xFF;
    accel_bias_reg[1] = (-accel_bias[0] / 4) >> 8;
    accel_bias_reg[2] = (-accel_bias[1] / 4) & 0xFF;
    accel_bias_reg[3] = (-accel_bias[1] / 4) >> 8;
    accel_bias_reg[4] = (-accel_bias[2] / 4) & 0xFF;
    accel_bias_reg[5] = (-accel_bias[2] / 4) >> 8;
    
    MPU9250_WriteRegister_Hardware(MPU9250_XA_OFFSET_H, accel_bias_reg[1], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_XA_OFFSET_L, accel_bias_reg[0], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_YA_OFFSET_H, accel_bias_reg[3], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_YA_OFFSET_L, accel_bias_reg[2], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_ZA_OFFSET_H, accel_bias_reg[5], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_ZA_OFFSET_L, accel_bias_reg[4], 1);
    
    // 6. 写入陀螺仪偏移寄存器
    uint8_t gyro_bias_reg[6];
    gyro_bias_reg[0] = (-gyro_bias[0] / 4) & 0xFF;
    gyro_bias_reg[1] = (-gyro_bias[0] / 4) >> 8;
    gyro_bias_reg[2] = (-gyro_bias[1] / 4) & 0xFF;
    gyro_bias_reg[3] = (-gyro_bias[1] / 4) >> 8;
    gyro_bias_reg[4] = (-gyro_bias[2] / 4) & 0xFF;
    gyro_bias_reg[5] = (-gyro_bias[2] / 4) >> 8;
    
    MPU9250_WriteRegister_Hardware(MPU9250_XG_OFFSET_H, gyro_bias_reg[1], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_XG_OFFSET_L, gyro_bias_reg[0], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_YG_OFFSET_H, gyro_bias_reg[3], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_YG_OFFSET_L, gyro_bias_reg[2], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_ZG_OFFSET_H, gyro_bias_reg[5], 1);
    MPU9250_WriteRegister_Hardware(MPU9250_ZG_OFFSET_L, gyro_bias_reg[4], 1);
    
    // 7. 恢复原始配置
    MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x00, 1);   // 禁用FIFO
    MPU9250_WriteRegister_Hardware(MPU9250_FIFO_EN, 0x00, 1);     // 禁用所有FIFO
    MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x06, 1);      // 恢复DLPF设置
    MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x09, 1);  // 恢复采样率
}

void MPU9250_Getdata_Hardware(MPU9250_Data_Struct *Datastruct)
{
    uint8_t DataH, DataL;                                //定义数据高8位和低8位的变量
    uint8_t mag_buf[7] = {0};
    
    // 加速度
    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_XOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_XOUT_L, &DataL, 1);
    Datastruct->ACCEL_XOUT = (DataH << 8) | DataL;

    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_YOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_YOUT_L, &DataL, 1);
    Datastruct->ACCEL_YOUT = (DataH << 8) | DataL;

    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_ZOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_ZOUT_L, &DataL, 1);
    Datastruct->ACCEL_ZOUT = (DataH << 8) | DataL;

    // 陀螺仪
    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_XOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_XOUT_L, &DataL, 1);
    Datastruct->GYRO_XOUT = (DataH << 8) | DataL;

    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_YOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_YOUT_L, &DataL, 1);
    Datastruct->GYRO_YOUT = (DataH << 8) | DataL;

    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_ZOUT_H, &DataH, 1);
    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_ZOUT_L, &DataL, 1);
    Datastruct->GYRO_ZOUT = (DataH << 8) | DataL;
    
    //磁力计
    MPU9250_ReadRegister_Hardware(MPU9250_EXT_SENS_DATA, mag_buf, 7);
    printf("status 2: %d %d\n", mag_buf[0], mag_buf[1]);
    Datastruct->MAG_XOUT = (mag_buf[1] << 8) | mag_buf[0];
    Datastruct->MAG_YOUT = (mag_buf[3] << 8) | mag_buf[2];
    Datastruct->MAG_ZOUT = (mag_buf[5] << 8) | mag_buf[4];
    
    Datastruct->MAG_XOUT = Datastruct->MAG_XOUT  * ((axa_data[0] - 128) * 0.5f / 128 + 1);
    Datastruct->MAG_YOUT = Datastruct->MAG_YOUT  * ((axa_data[1] - 128) * 0.5f / 128 + 1);
    Datastruct->MAG_ZOUT = Datastruct->MAG_ZOUT  * ((axa_data[2] - 128) * 0.5f / 128 + 1);
}


void Task_MPU9250(void *pvParameters)
{
    uint8_t id;
    MPU9250_Data_Struct Dstruct;
    
    //硬件I2C方式
    MPU9250_Init_Hardware();
    
    //获取ID
    id = MPU9250_GetID_Hardware();
		if (id != MPU9250_ID)
		{
			printf("MPU9250 ID Error\n");
			return;
		}

    //显示
    lcd_show_string(10, 30, 40, 32, 32, "ID: ", RED);
    lcd_show_hex(60, 30, id, 2, 32, RED);
    
    while(1){
        //获取传感数据
        MPU9250_Getdata_Hardware(&Dstruct);
        
        LCD_ShowSignedNum(10, 60, Dstruct.ACCEL_XOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 100, Dstruct.ACCEL_YOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 140, Dstruct.ACCEL_ZOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 180, Dstruct.GYRO_XOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 220, Dstruct.GYRO_YOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 260, Dstruct.GYRO_ZOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 300, Dstruct.MAG_XOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 340, Dstruct.MAG_YOUT, 6, 32, RED);
        LCD_ShowSignedNum(10, 380, Dstruct.MAG_ZOUT, 6, 32, RED);
        
        // 显示姿态角
//        LCD_ShowSignedNum(200, 60, (int16_t)(ekf.roll * 100), 6, 32, RED);
//        LCD_ShowSignedNum(200, 100, (int16_t)(ekf.pitch * 100), 6, 32, RED);
//        LCD_ShowSignedNum(200, 140, (int16_t)(ekf.yaw * 100), 6, 32, RED);
        Sensor_Data Sdata;
				Sdata.timestamp = xTaskGetTickCount();  // 记录采集时间
				xQueueSend(sensor_data_queue, );
        vTaskDelay(10);
    }
}

#endif

