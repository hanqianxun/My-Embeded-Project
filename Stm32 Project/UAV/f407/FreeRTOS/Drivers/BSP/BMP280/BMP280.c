
#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "./BSP/BMP280/BMP280.h"
#include "./BSP/BMP280/BMP280_Register.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"


//软件I2C
#ifdef BMP280_SW
#define BMP280_I2C_GPIO_PORT GPIOB
#define BMP280_I2C_SCL_GPIO_PIN GPIO_PIN_8
#define BMP280_I2C_SDA_GPIO_PIN GPIO_PIN_9

IIC_PinConfigTypeDef BMP280_SCLStruct;
IIC_PinConfigTypeDef BMP280_SDAStruct;


void BMP280_WriteRegister(uint8_t Register_Address, uint8_t data)
{
	uint8_t ack;	
	
	MyI2C_Start(&BMP280_SCLStruct, &BMP280_SDAStruct); //I2C开始
	
	MyI2C_SendByte(BMP280_Address_Write, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送带读写的从机地址
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_SendByte(Register_Address, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送写寄存器地址
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_SendByte(data, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送写内容
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	//等待ack
	//printf("ack:0x%02x\r\n", ack);
	
	MyI2C_Stop(&BMP280_SCLStruct, &BMP280_SDAStruct); //I2C结束
}

uint8_t BMP280_ReadRegister(uint8_t Register_Address)
{
	uint8_t data;
	uint8_t ack;
	
	MyI2C_Start(&BMP280_SCLStruct, &BMP280_SDAStruct); //I2C开始
	
	MyI2C_SendByte(BMP280_Address_Write, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送带读写的从机地址
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	
	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	
	MyI2C_SendByte(Register_Address, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送写寄存器地址
	//等待ack
	
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	//因为一旦发送读寄存器后，主机立马变为接收时序，从机为发送时序，还来不及指定读的地址
	//因此先通过写指定寄存器，然后再重新启动，发送读寄存器命令即可。
	MyI2C_Start(&BMP280_SCLStruct, &BMP280_SDAStruct); //I2C开始
	
	MyI2C_SendByte(BMP280_Address_Read, &BMP280_SCLStruct, &BMP280_SDAStruct); //发送带读写的从机地址
	//printf("SCL: 0x%02x", HAL_GPIO_ReadPin(BMP280_SCLStruct.GPIO_Port, BMP280_SCLStruct.GPIO_Pin));
	//等待ack
	ack = MyI2C_Wait_Ack(&BMP280_SCLStruct, &BMP280_SDAStruct);	//等待ack
	printf("1ack:0x%02x\r\n", ack);
	
	
	data = MyI2C_RecvByte(&BMP280_SCLStruct, &BMP280_SDAStruct);
	
	MyI2C_Nack(&BMP280_SCLStruct, &BMP280_SDAStruct);
	
	MyI2C_Stop(&BMP280_SCLStruct, &BMP280_SDAStruct);
	
	return data;
}

uint8_t BMP280_GetID()
{
	return BMP280_ReadRegister(BMP280_WHO_AM_I);
}

void BMP280_Getdata(BMP280_Data_Struct *Datastruct)
{
	uint8_t DataH, DataL;								//定义数据高8位和低8位的变量
	
	//加速度
	DataH = BMP280_ReadRegister(BMP280_ACCEL_XOUT_H);
	DataL = BMP280_ReadRegister(BMP280_ACCEL_XOUT_L);
	Datastruct->ACCEL_XOUT = DataH << 8 | DataL;
	
	DataH = BMP280_ReadRegister(BMP280_ACCEL_YOUT_H);
	DataL = BMP280_ReadRegister(BMP280_ACCEL_YOUT_L);
	Datastruct->ACCEL_YOUT = DataH << 8 | DataL;
	
	DataH = BMP280_ReadRegister(BMP280_ACCEL_ZOUT_H);
	DataL = BMP280_ReadRegister(BMP280_ACCEL_ZOUT_L);
	Datastruct->ACCEL_ZOUT = DataH << 8 | DataL;
	
	
	//陀螺仪
	DataH = BMP280_ReadRegister(BMP280_GYRO_XOUT_H);
	DataL = BMP280_ReadRegister(BMP280_GYRO_XOUT_L);
	Datastruct->GYRO_XOUT = DataH << 8 | DataL;
	
	DataH = BMP280_ReadRegister(BMP280_GYRO_YOUT_H);
	DataL = BMP280_ReadRegister(BMP280_GYRO_YOUT_L);
	Datastruct->GYRO_YOUT = DataH << 8 | DataL;
	
	DataH = BMP280_ReadRegister(BMP280_GYRO_ZOUT_H);
	DataL = BMP280_ReadRegister(BMP280_GYRO_ZOUT_L);
	Datastruct->GYRO_ZOUT = DataH << 8 | DataL;
}


void BMP280_Init()
{
	BMP280_SCLStruct.GPIO_Port = BMP280_I2C_GPIO_PORT;
	BMP280_SCLStruct.GPIO_Pin = BMP280_I2C_SCL_GPIO_PIN;
	BMP280_SDAStruct.GPIO_Port = BMP280_I2C_GPIO_PORT;
	BMP280_SDAStruct.GPIO_Pin = BMP280_I2C_SDA_GPIO_PIN;
	
	MyI2C_Init(&BMP280_SCLStruct, &BMP280_SDAStruct);
	delay_ms(100); // 等待BMP280上电稳定
	
	/*BMP280寄存器初始化，需要对照BMP280手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
	BMP280_WriteRegister(BMP280_PWR_MGMT_1, 0x01);		//电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
	BMP280_WriteRegister(BMP280_PWR_MGMT_2, 0x00);		//电源管理寄存器2，保持默认值0，所有轴均不待机
	BMP280_WriteRegister(BMP280_SMPLRT_DIV, 0x09);		//采样率分频寄存器，配置采样率
	BMP280_WriteRegister(BMP280_CONFIG, 0x06);			//配置寄存器，配置DLPF
	BMP280_WriteRegister(BMP280_GYRO_CONFIG, 0x18);	//陀螺仪配置寄存器，选择满量程为±2000°/s
	BMP280_WriteRegister(BMP280_ACCEL_CONFIG, 0x18);	//加速度计配置寄存器，选择满量程为±16g
}

//硬件I2C
#else

static I2C_HandleTypeDef BMP280_InitStruct = {0};
static uint8_t calib_data[24] = {0};  // 存储校准参数

#define BMP280_I2CX_INT             I2C1
#define BMP280_I2CX_CLK_ENABLE()    do { __HAL_RCC_I2C1_CLK_ENABLE(); } while(0)
#define BMP280_GPIO_PORT            GPIOB
#define BMP280_SCL_GPIO_PIN         GPIO_PIN_6
#define BMP280_SDA_GPIO_PIN         GPIO_PIN_7
#define BMP280_GPIO_CLK_ENABLE()    do { __HAL_RCC_GPIOB_CLK_ENABLE(); } while(0)

TaskHandle_t Task_BMP280_Task_Handler;  /* 任务句柄 */

// 校准参数结构体（数据手册4.2节）
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
} BMP280_CalibStruct;

BMP280_CalibStruct bmp280_calib;
int32_t t_fine;  // 温度补偿中间变量


/**
 * @brief 硬件初始化（I2C和GPIO配置）
 */
//void BMP280_Init_Hardware(void) {
//    HAL_StatusTypeDef status;
//    
//    // 使能时钟
//    BMP280_I2CX_CLK_ENABLE();
//    BMP280_GPIO_CLK_ENABLE();
//    
//    // GPIO初始化（I2C复用）
//    GPIO_InitTypeDef GPIO_InitStruct = {0};
//    GPIO_InitStruct.Pin = BMP280_SCL_GPIO_PIN | BMP280_SDA_GPIO_PIN;
//    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
//    GPIO_InitStruct.Pull = GPIO_PULLUP;
//    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
//    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;  // 根据实际复用功能修改
//    HAL_GPIO_Init(BMP280_GPIO_PORT, &GPIO_InitStruct);
//    
//    // I2C初始化
//    BMP280_InitStruct.Instance = BMP280_I2CX_INT;
//    BMP280_InitStruct.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
//    BMP280_InitStruct.Init.ClockSpeed = 10000;  // 高速模式
//    BMP280_InitStruct.Init.DutyCycle = I2C_DUTYCYCLE_2;
//    BMP280_InitStruct.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
//    BMP280_InitStruct.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
//    BMP280_InitStruct.Init.OwnAddress1 = 0x00;
//    BMP280_InitStruct.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
//    BMP280_InitStruct.Init.OwnAddress2 = 0x00;
//    
//    status = HAL_I2C_Init(&BMP280_InitStruct);
//    printf("I2C init status: %d\n", status);
//    
//    // 等待传感器上电稳定
//    vTaskDelay(10);
//    
//      // 读取校准参数（确保字节顺序正确）
//    BMP280_ReadRegister_Hardware(0x88, calib_data, 24);
//    
//    // 解析校准参数（注意字节顺序）
//    bmp280_calib.dig_T1 = (uint16_t)((calib_data[1] << 8) | calib_data[0]);
//    bmp280_calib.dig_T2 = (int16_t)((calib_data[3] << 8) | calib_data[2]);
//    bmp280_calib.dig_T3 = (int16_t)((calib_data[5] << 8) | calib_data[4]);
//    
//    bmp280_calib.dig_P1 = (uint16_t)((calib_data[7] << 8) | calib_data[6]);
//    bmp280_calib.dig_P2 = (int16_t)((calib_data[9] << 8) | calib_data[8]);
//    bmp280_calib.dig_P3 = (int16_t)((calib_data[11] << 8) | calib_data[10]);
//    bmp280_calib.dig_P4 = (int16_t)((calib_data[13] << 8) | calib_data[12]);
//    bmp280_calib.dig_P5 = (int16_t)((calib_data[15] << 8) | calib_data[14]);
//    bmp280_calib.dig_P6 = (int16_t)((calib_data[17] << 8) | calib_data[16]);
//    bmp280_calib.dig_P7 = (int16_t)((calib_data[19] << 8) | calib_data[18]);
//    bmp280_calib.dig_P8 = (int16_t)((calib_data[21] << 8) | calib_data[20]);
//    bmp280_calib.dig_P9 = (int16_t)((calib_data[23] << 8) | calib_data[22]);
//		
//		
//    // 复位传感器
//    BMP280_WriteRegister_Hardware(BMP280_RESET_REG, BMP280_RESET_VALUE, 1);
//    vTaskDelay(20);  // 等待复位完成（数据手册要求至少2ms）
//    
//    
//    // 配置工作模式（数据手册5.3节）
//    // 模式：正常模式，温度采样：x4，气压采样：x4，滤波系数：16
//    BMP280_WriteRegister_Hardware(BMP280_CONFIG_REG, 0x5C, 1);
//    BMP280_WriteRegister_Hardware(BMP280_CTRLMEAS_REG, 0x73, 1);
//}

/**
 * @brief 向寄存器写入数据
 * @param reg 寄存器地址
 * @param data 要写入的数据
 * @param size 数据长度
 */
void BMP280_WriteRegister_Hardware(uint8_t reg, uint8_t data, uint16_t size) {
    HAL_StatusTypeDef status;
    status = HAL_I2C_Mem_Write(&BMP280_InitStruct, BMP280_Address_7, reg, 
                              I2C_MEMADD_SIZE_8BIT, &data, size, 100);
    if (status != HAL_OK) {
        printf("write error: regiter 0x%02X, status%d\n", reg, status);
    }
}

///**
// * @brief 从寄存器读取数据
// * @param reg 寄存器地址
// * @param data 存储读取数据的缓冲区
// * @param size 读取长度
// */
//void BMP280_ReadRegister_Hardware(uint8_t reg, uint8_t *data, uint16_t size) {
//    HAL_StatusTypeDef status;
//    status = HAL_I2C_Mem_Read(&BMP280_InitStruct, BMP280_Address_7, reg, 
//                             I2C_MEMADD_SIZE_8BIT, data, size, 100);
//    if (status != HAL_OK) {
//        printf("read error: register 0x%02X, status %d\n", reg, status);
//    }
//}

/**
 * @brief 获取芯片ID
 * @return 芯片ID（应为0x58）
 */
uint8_t BMP280_GetID_Hardware(void) {
    uint8_t id;
    BMP280_ReadRegister_Hardware(BMP280_CHIPID_REG, &id, 1);
    return id;
}

/**
 * @brief 温度补偿计算（数据手册8.2节）
 * @param adc_T 原始温度数据
 * @return 补偿后的温度（单位：0.01°C）
 */
int32_t BMP280_compensate_T(int32_t adc_T) {
    int32_t var1, var2, T;
    
    var1 = ((((adc_T >> 3) - ((int32_t)bmp280_calib.dig_T1 << 1))) * 
           ((int32_t)bmp280_calib.dig_T2)) >> 11;
           
    var2 = (((((adc_T >> 4) - ((int32_t)bmp280_calib.dig_T1)) * 
           ((adc_T >> 4) - ((int32_t)bmp280_calib.dig_T1))) >> 12) * 
           ((int32_t)bmp280_calib.dig_T3)) >> 14;
           
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

/**
 * @brief 气压补偿计算（数据手册8.1节）
 * @param adc_P 原始气压数据
 * @return 补偿后的气压（单位：Pa）
 */
uint32_t BMP280_compensate_P(int32_t adc_P) {
    int64_t var1, var2, p;
    
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)bmp280_calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)bmp280_calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)bmp280_calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)bmp280_calib.dig_P3) >> 8) + 
           ((var1 * (int64_t)bmp280_calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bmp280_calib.dig_P1) >> 33;
    
    if (var1 == 0) {
        return 0;  // 避免除以零
    }
    
    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)bmp280_calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)bmp280_calib.dig_P8) * p) >> 19;
    
    p = ((p + var1 + var2) >> 8) + (((int64_t)bmp280_calib.dig_P7) << 4);
    return (uint32_t)p;
}

///**
// * @brief 读取传感器数据并进行补偿
// * @param data 存储数据的结构体指针
// */
//void BMP280_Getdata_Hardware(BMP280_Data_Struct *data) {
//    uint8_t raw_data[6];
//    int32_t adc_T, adc_P;
//    
//    // 等待测量完成
//    uint8_t status;
//    do {
//        BMP280_ReadRegister_Hardware(BMP280_STATUS_REG, &status, 1);
//    } while (status & BMP280_MEASURING);
//    
//    // 读取温度和气压原始数据（6字节：压力MSB、LSB、XLSB + 温度MSB、LSB、XLSB）
//    BMP280_ReadRegister_Hardware(BMP280_PRESSURE_MSB_REG, raw_data, 6);		
//    
//    // 组合温度数据（20位）
//    adc_T = ((int32_t)raw_data[3] << 12) | ((int32_t)raw_data[4] << 4 ) | ((int32_t)raw_data[5] >> 4);
//    // 组合气压数据（20位）
//    adc_P = ((int32_t)raw_data[0] << 12) | ((int32_t)raw_data[1] << 4) | ((int32_t)raw_data[2] >> 4);
//		
//    // 计算补偿后的值
//    data->temperature = BMP280_compensate_T(adc_T);
//    data->pressure = BMP280_compensate_P(adc_P);
//}

///**
// * @brief BMP280任务函数
// */
//void Task_BMP280(void *pvParameters) {
//    uint8_t id;
//    BMP280_Data_Struct data;
//    char temp_str[24], press_str[24];  // 增加缓冲区大小
//    
//    // 初始化硬件
//    BMP280_Init_Hardware();
//    
//    // 验证设备ID
//    id = BMP280_GetID_Hardware();
//    lcd_show_string(10, 30, 80, 32, 32, "ID: ", RED);
//    lcd_show_hex(60, 30, id, 2, 32, RED);
//    
//    if (id != 0x58) {
//        lcd_show_string(10, 60, 200, 32, 32, "Device Error", RED);
//        while (1) vTaskDelay(1000);
//    }
//    
//    while (1) {
//        BMP280_Getdata_Hardware(&data);
//        
//        // 格式化数据
//        sprintf(temp_str, "Temp: %.2f C", data.temperature / 100.0f);
//        sprintf(press_str, "Press: %.2f hPa", data.pressure / 100.0f);
//        
//        // 显示数据
//        lcd_show_string(10, 80, 200, 32, 32, temp_str, RED);
//        lcd_show_string(10, 120, 400, 32, 32, press_str, RED);
//        
//        vTaskDelay(10);
//    }
//}
void BMP280_Init_Hardware(void) {
    HAL_StatusTypeDef status;
    
    // 使能时钟
    BMP280_I2CX_CLK_ENABLE();
    BMP280_GPIO_CLK_ENABLE();
    
    // GPIO初始化（I2C复用）
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = BMP280_SCL_GPIO_PIN | BMP280_SDA_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;  // 根据实际复用功能修改
    HAL_GPIO_Init(BMP280_GPIO_PORT, &GPIO_InitStruct);
    
    // I2C初始化
    BMP280_InitStruct.Instance = BMP280_I2CX_INT;
    BMP280_InitStruct.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    BMP280_InitStruct.Init.ClockSpeed = 100000;  // 高速模式
    BMP280_InitStruct.Init.DutyCycle = I2C_DUTYCYCLE_2;
    BMP280_InitStruct.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    BMP280_InitStruct.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    BMP280_InitStruct.Init.OwnAddress1 = 0x00;
    BMP280_InitStruct.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    BMP280_InitStruct.Init.OwnAddress2 = 0x00;
    
    status = HAL_I2C_Init(&BMP280_InitStruct);
    printf("I2C init status: %d\n", status);
    
    // 等待传感器上电稳定
    vTaskDelay(10);
    
      // 读取校准参数（确保字节顺序正确）
    printf("Reading calibration data...\n");
    BMP280_ReadRegister_Hardware(0x88, calib_data, 24);
    
    // 打印校准参数
    printf("Calibration data: ");
    for(int i = 0; i < 24; i++) {
        printf("%02X ", calib_data[i]);
        if((i+1) % 8 == 0) printf("\n");
    }
    printf("\n");
    
    // 重新解析校准参数 - 特别注意符号处理
    bmp280_calib.dig_T1 = (uint16_t)((calib_data[1] << 8) | calib_data[0]);
    bmp280_calib.dig_T2 = (int16_t)((calib_data[3] << 8) | calib_data[2]);
    bmp280_calib.dig_T3 = (int16_t)((calib_data[5] << 8) | calib_data[4]);
    
    bmp280_calib.dig_P1 = (uint16_t)((calib_data[7] << 8) | calib_data[6]);
    bmp280_calib.dig_P2 = (int16_t)((calib_data[9] << 8) | calib_data[8]);
    bmp280_calib.dig_P3 = (int16_t)((calib_data[11] << 8) | calib_data[10]);
    bmp280_calib.dig_P4 = (int16_t)((calib_data[13] << 8) | calib_data[12]);
    bmp280_calib.dig_P5 = (int16_t)((calib_data[15] << 8) | calib_data[14]);
    bmp280_calib.dig_P6 = (int16_t)((calib_data[17] << 8) | calib_data[16]);
    bmp280_calib.dig_P7 = (int16_t)((calib_data[19] << 8) | calib_data[18]);
    bmp280_calib.dig_P8 = (int16_t)((calib_data[21] << 8) | calib_data[20]);
    bmp280_calib.dig_P9 = (int16_t)((calib_data[23] << 8) | calib_data[22]);
    
    // 添加额外的调试信息，检查符号扩展是否正确
    printf("Raw calibration values (before sign extension):\n");
    printf("dig_P2 raw: 0x%04X\n", (calib_data[9] << 8) | calib_data[8]);
    printf("dig_P3 raw: 0x%04X\n", (calib_data[11] << 8) | calib_data[10]);
    printf("dig_P4 raw: 0x%04X\n", (calib_data[13] << 8) | calib_data[12]);
    printf("dig_P5 raw: 0x%04X\n", (calib_data[15] << 8) | calib_data[14]);
    printf("dig_P6 raw: 0x%04X\n", (calib_data[17] << 8) | calib_data[16]);
    printf("dig_P7 raw: 0x%04X\n", (calib_data[19] << 8) | calib_data[18]);
    printf("dig_P8 raw: 0x%04X\n", (calib_data[21] << 8) | calib_data[20]);
    printf("dig_P9 raw: 0x%04X\n", (calib_data[23] << 8) | calib_data[22]);
    
    // 打印解析后的校准参数
    printf("Calibration parameters:\n");
    printf("dig_T1: %u\n", bmp280_calib.dig_T1);
    printf("dig_T2: %d (0x%04X)\n", bmp280_calib.dig_T2, (uint16_t)bmp280_calib.dig_T2);
    printf("dig_T3: %d (0x%04X)\n", bmp280_calib.dig_T3, (uint16_t)bmp280_calib.dig_T3);
    printf("dig_P1: %u\n", bmp280_calib.dig_P1);
    printf("dig_P2: %d (0x%04X)\n", bmp280_calib.dig_P2, (uint16_t)bmp280_calib.dig_P2);
    printf("dig_P3: %d (0x%04X)\n", bmp280_calib.dig_P3, (uint16_t)bmp280_calib.dig_P3);
    printf("dig_P4: %d (0x%04X)\n", bmp280_calib.dig_P4, (uint16_t)bmp280_calib.dig_P4);
    printf("dig_P5: %d (0x%04X)\n", bmp280_calib.dig_P5, (uint16_t)bmp280_calib.dig_P5);
    printf("dig_P6: %d (0x%04X)\n", bmp280_calib.dig_P6, (uint16_t)bmp280_calib.dig_P6);
    printf("dig_P7: %d (0x%04X)\n", bmp280_calib.dig_P7, (uint16_t)bmp280_calib.dig_P7);
    printf("dig_P8: %d (0x%04X)\n", bmp280_calib.dig_P8, (uint16_t)bmp280_calib.dig_P8);
    printf("dig_P9: %d (0x%04X)\n", bmp280_calib.dig_P9, (uint16_t)bmp280_calib.dig_P9);
    
    // 复位传感器
    printf("Resetting sensor...\n");
    BMP280_WriteRegister_Hardware(BMP280_RESET_REG, BMP280_RESET_VALUE, 1);
    vTaskDelay(20);  // 等待复位完成（数据手册要求至少2ms）
    
    // 配置工作模式（数据手册5.3节）
    // 模式：正常模式，温度采样：x4，气压采样：x4，滤波系数：16
    printf("Configuring sensor...\n");
    BMP280_WriteRegister_Hardware(BMP280_CONFIG_REG, 0x5C, 1);
    BMP280_WriteRegister_Hardware(BMP280_CTRLMEAS_REG, 0x73, 1);
    
    // 验证配置
    uint8_t config_reg, ctrl_meas_reg;
    BMP280_ReadRegister_Hardware(BMP280_CONFIG_REG, &config_reg, 1);
    BMP280_ReadRegister_Hardware(BMP280_CTRLMEAS_REG, &ctrl_meas_reg, 1);
    printf("Config register: 0x%02X\n", config_reg);
    printf("Ctrl_meas register: 0x%02X\n", ctrl_meas_reg);
}

/**
 * @brief 从寄存器读取数据
 * @param reg 寄存器地址
 * @param data 存储读取数据的缓冲区
 * @param size 读取长度
 */
void BMP280_ReadRegister_Hardware(uint8_t reg, uint8_t *data, uint16_t size) {
    HAL_StatusTypeDef status;
    status = HAL_I2C_Mem_Read(&BMP280_InitStruct, BMP280_Address_7, reg, 
                             I2C_MEMADD_SIZE_8BIT, data, size, 100);
    if (status != HAL_OK) {
        printf("read error: register 0x%02X, status %d\n", reg, status);
    } else {
        // 调试输出：打印读取的寄存器值
        if(size == 1) {
            printf("Read reg 0x%02X: 0x%02X\n", reg, data[0]);
        } else {
            printf("Read reg 0x%02X (%d bytes): ", reg, size);
            for(int i = 0; i < size; i++) {
                printf("%02X ", data[i]);
            }
            printf("\n");
        }
    }
}

/**
 * @brief 读取传感器数据并进行补偿
 * @param data 存储数据的结构体指针
 */
void BMP280_Getdata_Hardware(BMP280_Data_Struct *data) {
    uint8_t raw_data[6];
    int32_t adc_T, adc_P;
    
    // 等待测量完成
    uint8_t status;
    int timeout = 0;
    do {
        BMP280_ReadRegister_Hardware(BMP280_STATUS_REG, &status, 1);
        timeout++;
        if(timeout > 100) {
            printf("Timeout waiting for measurement completion\n");
            break;
        }
        vTaskDelay(1);
    } while (status & BMP280_MEASURING);
    
    printf("Measurement status: 0x%02X, timeout: %d\n", status, timeout);
    
    // 读取温度和气压原始数据（6字节：压力MSB、LSB、XLSB + 温度MSB、LSB、XLSB）
    printf("Reading raw data...\n");
    BMP280_ReadRegister_Hardware(BMP280_PRESSURE_MSB_REG, raw_data, 6);
    
    // 打印原始数据
    printf("Raw data bytes: ");
    for(int i = 0; i < 6; i++) {
        printf("0x%02X ", raw_data[i]);
    }
    printf("\n");
    
    // 组合温度数据（20位）
    adc_T = ((int32_t)raw_data[3] << 12) | ((int32_t)raw_data[4] << 4 ) | ((int32_t)raw_data[5] >> 4);
    // 组合气压数据（20位）
    adc_P = ((int32_t)raw_data[0] << 12) | ((int32_t)raw_data[1] << 4) | ((int32_t)raw_data[2] >> 4);
    
    printf("Raw ADC temperature: %d (0x%06x)\n", adc_T, adc_T);
    printf("Raw ADC pressure: %d (0x%06x)\n", adc_P, adc_P);
    
    // 计算补偿后的值
    data->temperature = BMP280_compensate_T(adc_T);
    data->pressure = BMP280_compensate_P(adc_P) / 256; //手册中校验完返回的数据需要除256，因为32高24为整数部分，低8为小数部分。
    
    printf("Compensated temperature: %d (%.2f C)\n", data->temperature, data->temperature / 100.0f);
    printf("Compensated pressure: %d (%.2f hPa)\n", data->pressure, data->pressure / 100.0f);
    printf("t_fine: %d\n", t_fine);
}

/**
 * @brief BMP280任务函数
 */
void Task_BMP280(void *pvParameters) {
    uint8_t id;
    BMP280_Data_Struct data;
    char temp_str[24], press_str[24];  // 增加缓冲区大小
    
    // 初始化硬件
    BMP280_Init_Hardware();
    
    // 验证设备ID
    printf("Reading device ID...\n");
    id = BMP280_GetID_Hardware();
    printf("Device ID: 0x%02X\n", id);
    lcd_show_string(10, 30, 80, 32, 32, "ID: ", RED);
    lcd_show_hex(60, 30, id, 2, 32, RED);
    
    if (id != 0x58) {
        printf("Error: Device ID mismatch. Expected 0x58, got 0x%02X\n", id);
        lcd_show_string(10, 60, 200, 32, 32, "Device Error", RED);
        while (1) vTaskDelay(1000);
    } else {
        printf("Device ID verified successfully\n");
    }
    
    int read_count = 0;
    while (1) {
        printf("\n--- Reading #%d ---\n", ++read_count);
        BMP280_Getdata_Hardware(&data);
        
        // 格式化数据
        sprintf(temp_str, "Temp: %.2f C", data.temperature / 100.0f);
        sprintf(press_str, "Press: %.2f hPa", data.pressure / 100.0f);
        
        // 显示数据
        lcd_show_string(10, 80, 200, 32, 32, temp_str, RED);
        lcd_show_string(10, 120, 400, 32, 32, press_str, RED);
        
        vTaskDelay(1000); // 改为1秒延迟，便于观察调试信息
    }
}
#endif
