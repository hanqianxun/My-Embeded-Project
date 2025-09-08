
//#include "./SYSTEM/delay/delay.h"
//#include "./BSP/IIC/myiic.h"
//#include "./BSP/MPU9250/MPU9250.h"
//#include "./BSP/MPU9250/MPU9250_Register.h"
//#include "./BSP/MPU9250/MPU9250_EKF.h"
//#include "stm32f4xx_hal.h"
//#include "stdio.h"
//#include "./BSP/LCD/lcd.h"
//#include "stm32f4xx_hal_i2c.h"
//#include "math.h"


////软件I2C
//#ifdef MPU9250_SW
//#define MPU9250_I2C_GPIO_PORT GPIOB
//#define MPU9250_I2C_SCL_GPIO_PIN GPIO_PIN_8
//#define MPU9250_I2C_SDA_GPIO_PIN GPIO_PIN_9

//IIC_PinConfigTypeDef MPU9250_SCLStruct;
//IIC_PinConfigTypeDef MPU9250_SDAStruct;


//void MPU9250_WriteRegister(uint8_t Register_Address, uint8_t data)
//{
//	uint8_t ack;	
//	
//	MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
//	
//	MyI2C_SendByte(MPU9250_Address_Write, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	//等待ack
//	//printf("ack:0x%02x\r\n", ack);
//	
//	MyI2C_SendByte(Register_Address, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写寄存器地址
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	//等待ack
//	//printf("ack:0x%02x\r\n", ack);
//	
//	MyI2C_SendByte(data, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写内容
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	//等待ack
//	//printf("ack:0x%02x\r\n", ack);
//	
//	MyI2C_Stop(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C结束
//}

//uint8_t MPU9250_ReadRegister(uint8_t Register_Address)
//{
//	uint8_t data;
//	uint8_t ack;
//	
//	MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
//	
//	MyI2C_SendByte(MPU9250_Address_Write, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	
//	//等待ack
//	printf("1ack:0x%02x\r\n", ack);
//	
//	
//	
//	MyI2C_SendByte(Register_Address, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送写寄存器地址
//	//等待ack
//	
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	//等待ack
//	printf("1ack:0x%02x\r\n", ack);
//	
//	
//	//因为一旦发送读寄存器后，主机立马变为接收时序，从机为发送时序，还来不及指定读的地址
//	//因此先通过写指定寄存器，然后再重新启动，发送读寄存器命令即可。
//	MyI2C_Start(&MPU9250_SCLStruct, &MPU9250_SDAStruct); //I2C开始
//	
//	MyI2C_SendByte(MPU9250_Address_Read, &MPU9250_SCLStruct, &MPU9250_SDAStruct); //发送带读写的从机地址
//	//printf("SCL: 0x%02x", HAL_GPIO_ReadPin(MPU9250_SCLStruct.GPIO_Port, MPU9250_SCLStruct.GPIO_Pin));
//	//等待ack
//	ack = MyI2C_Wait_Ack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);	//等待ack
//	printf("1ack:0x%02x\r\n", ack);
//	
//	
//	data = MyI2C_RecvByte(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
//	
//	MyI2C_Nack(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
//	
//	MyI2C_Stop(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
//	
//	return data;
//}

//uint8_t MPU9250_GetID()
//{
//	return MPU9250_ReadRegister(MPU9250_WHO_AM_I);
//}

//void MPU9250_Getdata(MPU9250_Data_Struct *Datastruct)
//{
//	uint8_t DataH, DataL;								//定义数据高8位和低8位的变量
//	
//	//加速度
//	DataH = MPU9250_ReadRegister(MPU9250_ACCEL_XOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_ACCEL_XOUT_L);
//	Datastruct->ACCEL_XOUT = DataH << 8 | DataL;
//	
//	DataH = MPU9250_ReadRegister(MPU9250_ACCEL_YOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_ACCEL_YOUT_L);
//	Datastruct->ACCEL_YOUT = DataH << 8 | DataL;
//	
//	DataH = MPU9250_ReadRegister(MPU9250_ACCEL_ZOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_ACCEL_ZOUT_L);
//	Datastruct->ACCEL_ZOUT = DataH << 8 | DataL;
//	
//	
//	//陀螺仪
//	DataH = MPU9250_ReadRegister(MPU9250_GYRO_XOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_GYRO_XOUT_L);
//	Datastruct->GYRO_XOUT = DataH << 8 | DataL;
//	
//	DataH = MPU9250_ReadRegister(MPU9250_GYRO_YOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_GYRO_YOUT_L);
//	Datastruct->GYRO_YOUT = DataH << 8 | DataL;
//	
//	DataH = MPU9250_ReadRegister(MPU9250_GYRO_ZOUT_H);
//	DataL = MPU9250_ReadRegister(MPU9250_GYRO_ZOUT_L);
//	Datastruct->GYRO_ZOUT = DataH << 8 | DataL;
//}


//void MPU9250_Init()
//{
//	MPU9250_SCLStruct.GPIO_Port = MPU9250_I2C_GPIO_PORT;
//	MPU9250_SCLStruct.GPIO_Pin = MPU9250_I2C_SCL_GPIO_PIN;
//	MPU9250_SDAStruct.GPIO_Port = MPU9250_I2C_GPIO_PORT;
//	MPU9250_SDAStruct.GPIO_Pin = MPU9250_I2C_SDA_GPIO_PIN;
//	
//	MyI2C_Init(&MPU9250_SCLStruct, &MPU9250_SDAStruct);
//	delay_ms(100); // 等待MPU9250上电稳定
//	
//	/*MPU9250寄存器初始化，需要对照MPU9250手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
//	MPU9250_WriteRegister(MPU9250_PWR_MGMT_1, 0x01);		//电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
//	MPU9250_WriteRegister(MPU9250_PWR_MGMT_2, 0x00);		//电源管理寄存器2，保持默认值0，所有轴均不待机
//	MPU9250_WriteRegister(MPU9250_SMPLRT_DIV, 0x09);		//采样率分频寄存器，配置采样率
//	MPU9250_WriteRegister(MPU9250_CONFIG, 0x06);			//配置寄存器，配置DLPF
//	MPU9250_WriteRegister(MPU9250_GYRO_CONFIG, 0x18);	//陀螺仪配置寄存器，选择满量程为±2000°/s
//	MPU9250_WriteRegister(MPU9250_ACCEL_CONFIG, 0x18);	//加速度计配置寄存器，选择满量程为±16g
//}

////硬件I2C
//#else

//static I2C_HandleTypeDef MPU9250_InitStruct = {0};
//static uint8_t axa_data[3] = {0};

//#define MPU9250_I2CX_INT								I2C1
//#define MPU9250_I2CX_CLK_ENABLE()				do { __HAL_RCC_I2C1_CLK_ENABLE(); }	while(0)
//#define MPU9250_GPIO_PORT								GPIOB
//#define MPU9250_SCL_GPIO_PIN						GPIO_PIN_6
//#define MPU9250_SDA_GPIO_PIN						GPIO_PIN_7
//#define MPU9250_GPIO_CLK_ENABLE()				do { __HAL_RCC_GPIOB_CLK_ENABLE(); } while(0)

//TaskHandle_t            Task_MPU9250_Task_Handler;  /* 任务句柄 */


//void MPU9250_Init_Hardware(void)
//{
//	HAL_StatusTypeDef status;
//	
//	MPU9250_I2CX_CLK_ENABLE();
//	MPU9250_GPIO_CLK_ENABLE();
//	
//	//GPIO Init
//	GPIO_InitTypeDef GPIO_InitStruct = {0};
//	
//	GPIO_InitStruct.Pin = MPU9250_SCL_GPIO_PIN | MPU9250_SDA_GPIO_PIN;
//	GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
//	GPIO_InitStruct.Pull = GPIO_PULLUP;
//	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
//	GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
//	
//	HAL_GPIO_Init(MPU9250_GPIO_PORT, &GPIO_InitStruct);
//	
//	//I2C Init
//	MPU9250_InitStruct.Instance = MPU9250_I2CX_INT;
//	MPU9250_InitStruct.Devaddress = MPU9250_Address_8;
//	MPU9250_InitStruct.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
//	MPU9250_InitStruct.Init.ClockSpeed = 400000;
//	MPU9250_InitStruct.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
//	MPU9250_InitStruct.Init.DutyCycle = I2C_DUTYCYCLE_2;
//	MPU9250_InitStruct.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
//	MPU9250_InitStruct.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
//	MPU9250_InitStruct.Init.OwnAddress1 = 0x00;
//	MPU9250_InitStruct.Init.OwnAddress2 = 0;
//	
//	status = HAL_I2C_Init(&MPU9250_InitStruct);
//	//printf("hal_i2c_init status： %d\n", status);
//	
//	//MPU9250 Init
//	vTaskDelay(10); // 等待MPU9250上电稳定
//	
//	//上电后先自检
//	uint8_t test = MPU9250_SelfTest();
//	printf("self test: %d\n", test);
//	
//	//再校验，将0漂写入offset寄存器
//	MPU9250_Calibrate();
//	
//	//开始配置寄存器
//	MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_1, 0x01, 1);		//电源管理寄存器1，取消睡眠模式，选择时钟源为X轴陀螺仪
//	MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_2, 0x00, 1);		//电源管理寄存器2，保持默认值0，所有轴均不待机
//	MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x09, 1);		//采样率分频寄存器，配置采样率
//	MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x06, 1);			//配置寄存器，配置DLPF
//	MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0x18, 1);	//陀螺仪配置寄存器，选择满量程为±2000°/s
//	MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0x18, 1);	//加速度计配置寄存器，选择满量程为±16g
//	
//	
//	// 使能I2C主模式（USER_CTRL寄存器0x6A，bit5=1） & 配置I2C主时钟为400kHz（I2C_MST_CLK=0x0D，参考文档表4）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_MST_CTRL, 0x0D, 1);
//	MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x20, 1);

//	// 步骤1：配置SLV0为写模式，使磁力计进入Fuse ROM模式（读取校准参数）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR & 0x7F, 1); // bit7为读写位，磁力计写地址（0x0C | 0x00）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x0A, 1); // 磁力计CNTL1寄存器（0x0A）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_DO, 0x0F, 1); // 写入0x0F（进入Fuse模式）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x81, 1); // 使能SLV0，写入1字节
//	vTaskDelay(100); // 等待模式切换（文档要求）

//	// 步骤2：配置SLV0为读模式，读取校准参数（ASAX~ASAZ，0x10-0x12）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR | 0x80, 1); // 
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x10, 1); // 从ASAX（0x10）开始读
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x83, 1); // 使能SLV0，读取3字节
//	vTaskDelay(100);  
//	
//	// 从MPU的EXT_SENS_DATA寄存器（0x49）读取校准参数
//	MPU9250_ReadRegister_Hardware(MPU9250_EXT_SENS_DATA, axa_data, 3); 

//	// 步骤3：配置SLV0为写模式，设置磁力计为连续测量模式2（16位输出）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR & 0x7F, 1); // 
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x0A, 1); // 磁力计CNTL1寄存器（0x0A）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_DO, 0x16, 1); // 写入0x16（连续模式2，16位）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x81, 1); // 使能SLV0，写入1字节
//	vTaskDelay(100);  
//	
//		// 步骤4：重新配置SLV0为读模式，读取磁力计数据（HXL~HZH，0x03-0x08）
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_ADDR, AK8963_ADDR | 0x80, 1); 
//	// 从HXL（0x03）开始读
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_REG, 0x03, 1); 
//	// 使能SLV0，读取7字节,因为连续模式，要求必须读一次st2，否则不再更新
//	MPU9250_WriteRegister_Hardware(MPU9250_I2C_SLV0_CTRL, 0x87, 1); 
//}


//void MPU9250_WriteRegister_Hardware(uint8_t Register_Address, uint8_t data, uint16_t size)
//{
//	HAL_StatusTypeDef status;
//	
//	status = HAL_I2C_Mem_Write(&MPU9250_InitStruct, MPU9250_Address_8, Register_Address, I2C_MEMADD_SIZE_8BIT, &data, size, 100);
//	if (status != HAL_OK)
//	{
//		// 错误处理
//		printf("write error %d\n", status);
//    //I2C_ErrorHandler(status);
//	}
//}


//void MPU9250_ReadRegister_Hardware(uint8_t Register_Address, uint8_t *data, uint16_t size)
//{
//	HAL_StatusTypeDef status;
//	
//	status = HAL_I2C_Mem_Read(&MPU9250_InitStruct, MPU9250_Address_8, Register_Address, I2C_MEMADD_SIZE_8BIT, data, size, 100);
//	if (status != HAL_OK)
//	{
//		// 错误处理
//		printf("read error %d\n", status);
//    //I2C_ErrorHandler(status);
//	}
//}

//uint8_t MPU9250_GetID_Hardware(void)
//{
//	uint8_t id = 0;
//	
//	MPU9250_ReadRegister_Hardware(MPU9250_WHO_AM_I, &id, 1);
//	
//	return id;
//}

//// MPU9250自检函数
//uint8_t MPU9250_SelfTest(void)
//{
//    uint8_t self_test_result = 0;
//    uint8_t self_test_data[6] = {0};
//    uint8_t factory_trim[6] = {0};
//    float factory_trim_coeff[3] = {0};
//    float response[3] = {0};
//    float deviation[3] = {0};
//    
//    // 保存当前配置
//    uint8_t gyro_config, accel_config;
//    MPU9250_ReadRegister_Hardware(MPU9250_GYRO_CONFIG, &gyro_config, 1);
//    MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_CONFIG, &accel_config, 1);
//    
//    // 1. 配置陀螺仪和加速度计为最大量程
//    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0xE0, 1);  // 使能自检，±2000°/s
//    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0xE0, 1); // 使能自检，±16g
//    vTaskDelay(100); // 等待稳定
//    
//    // 2. 读取自检输出
//    MPU9250_ReadRegister_Hardware(MPU9250_SELF_TEST_X_GYRO, self_test_data, 6);
//    
//    // 3. 恢复原始配置
//    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, gyro_config, 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, accel_config, 1);
//    vTaskDelay(100); // 等待稳定
//    
//    // 4. 计算工厂校准值
//    factory_trim_coeff[0] = 25.0f * 131.0f * powf(1.046f, factory_trim[0] - 1.0f);
//    factory_trim_coeff[1] = -25.0f * 131.0f * powf(1.046f, factory_trim[1] - 1.0f);
//    factory_trim_coeff[2] = 25.0f * 131.0f * powf(1.046f, factory_trim[2] - 1.0f);
//    
//    // 5. 计算自检响应
//    response[0] = (float)((self_test_data[0] & 0x1F) * 2);
//    response[1] = (float)((self_test_data[1] & 0x1F) * 2);
//    response[2] = (float)((self_test_data[2] & 0x1F) * 2);
//    
//    // 6. 计算偏差百分比
//    deviation[0] = (response[0] - factory_trim_coeff[0]) / factory_trim_coeff[0] * 100.0f;
//    deviation[1] = (response[1] - factory_trim_coeff[1]) / factory_trim_coeff[1] * 100.0f;
//    deviation[2] = (response[2] - factory_trim_coeff[2]) / factory_trim_coeff[2] * 100.0f;
//    
//    // 7. 检查是否在允许范围内（±14%）
//    if (fabs(deviation[0]) <= 14.0f && 
//        fabs(deviation[1]) <= 14.0f && 
//        fabs(deviation[2]) <= 14.0f) {
//        self_test_result = 1; // 自检通过
//    }
//    
//    return self_test_result;
//}

//// MPU9250零漂校准函数
//void MPU9250_Calibrate(void)
//{
//    int16_t accel_bias[3] = {0, 0, 0};
//    int16_t gyro_bias[3] = {0, 0, 0};
//    int32_t accel_temp[3] = {0, 0, 0};
//    int32_t gyro_temp[3] = {0, 0, 0};
//    uint8_t data[12];
//    uint16_t packet_count, fifo_count;
//    uint32_t samples = 500; // 采样次数
//    
//    // 1. 配置设备进行校准
//    MPU9250_WriteRegister_Hardware(MPU9250_PWR_MGMT_1, 0x01, 1);  // 选择最佳时钟源
//    MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x00, 1);  // 设置采样率为1kHz
//    MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x00, 1);      // 禁用DLPF
//    MPU9250_WriteRegister_Hardware(MPU9250_GYRO_CONFIG, 0x18, 1); // ±2000dps
//    MPU9250_WriteRegister_Hardware(MPU9250_ACCEL_CONFIG, 0x18, 1);// ±16g
//    MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x40, 1);   // 启用FIFO
//    MPU9250_WriteRegister_Hardware(MPU9250_FIFO_EN, 0x78, 1);     // 启用加速度计和陀螺仪FIFO
//    vTaskDelay(50);
//    
//    // 2. 采集数据
//    for (uint32_t i = 0; i < samples; i++) {
//        vTaskDelay(2); // 等待2ms采集数据
//        
//        // 读取FIFO计数
//        MPU9250_ReadRegister_Hardware(MPU9250_FIFO_COUNTH, data, 2);
//        fifo_count = ((uint16_t)data[0] << 8) | data[1];
//        
//        // 读取FIFO数据包
//        packet_count = fifo_count / 12;
//        for (uint16_t j = 0; j < packet_count; j++) {
//            MPU9250_ReadRegister_Hardware(MPU9250_FIFO_R_W, data, 12);
//            
//            // 累加加速度计数据
//            accel_temp[0] += (int16_t)(((int16_t)data[0] << 8) | data[1]);
//            accel_temp[1] += (int16_t)(((int16_t)data[2] << 8) | data[3]);
//            accel_temp[2] += (int16_t)(((int16_t)data[4] << 8) | data[5]);
//            
//            // 累加陀螺仪数据
//            gyro_temp[0] += (int16_t)(((int16_t)data[6] << 8) | data[7]);
//            gyro_temp[1] += (int16_t)(((int16_t)data[8] << 8) | data[9]);
//            gyro_temp[2] += (int16_t)(((int16_t)data[10] << 8) | data[11]);
//        }
//    }
//    
//    // 3. 计算平均值
//    for (int i = 0; i < 3; i++) {
//        accel_bias[i] = (int16_t)(accel_temp[i] / samples);
//        gyro_bias[i] = (int16_t)(gyro_temp[i] / samples);
//    }
//    
//    // 4. 移除重力对Z轴的影响（假设传感器水平放置）
//    if (accel_bias[2] > 0) {
//        accel_bias[2] -= (int16_t)(1.0f / 0.000488f); // 减去1g (±16g量程，灵敏度为0.000488f)
//    } else {
//        accel_bias[2] += (int16_t)(1.0f / 0.000488f);
//    }
//    
//    // 5. 写入偏移寄存器
//    uint8_t accel_bias_reg[6];
//    accel_bias_reg[0] = (-accel_bias[0] / 4) & 0xFF;
//    accel_bias_reg[1] = (-accel_bias[0] / 4) >> 8;
//    accel_bias_reg[2] = (-accel_bias[1] / 4) & 0xFF;
//    accel_bias_reg[3] = (-accel_bias[1] / 4) >> 8;
//    accel_bias_reg[4] = (-accel_bias[2] / 4) & 0xFF;
//    accel_bias_reg[5] = (-accel_bias[2] / 4) >> 8;
//    
//    MPU9250_WriteRegister_Hardware(MPU9250_XA_OFFSET_H, accel_bias_reg[1], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_XA_OFFSET_L, accel_bias_reg[0], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_YA_OFFSET_H, accel_bias_reg[3], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_YA_OFFSET_L, accel_bias_reg[2], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_ZA_OFFSET_H, accel_bias_reg[5], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_ZA_OFFSET_L, accel_bias_reg[4], 1);
//    
//    // 6. 写入陀螺仪偏移寄存器
//    uint8_t gyro_bias_reg[6];
//    gyro_bias_reg[0] = (-gyro_bias[0] / 4) & 0xFF;
//    gyro_bias_reg[1] = (-gyro_bias[0] / 4) >> 8;
//    gyro_bias_reg[2] = (-gyro_bias[1] / 4) & 0xFF;
//    gyro_bias_reg[3] = (-gyro_bias[1] / 4) >> 8;
//    gyro_bias_reg[4] = (-gyro_bias[2] / 4) & 0xFF;
//    gyro_bias_reg[5] = (-gyro_bias[2] / 4) >> 8;
//    
//    MPU9250_WriteRegister_Hardware(MPU9250_XG_OFFSET_H, gyro_bias_reg[1], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_XG_OFFSET_L, gyro_bias_reg[0], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_YG_OFFSET_H, gyro_bias_reg[3], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_YG_OFFSET_L, gyro_bias_reg[2], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_ZG_OFFSET_H, gyro_bias_reg[5], 1);
//    MPU9250_WriteRegister_Hardware(MPU9250_ZG_OFFSET_L, gyro_bias_reg[4], 1);
//    
//    // 7. 恢复原始配置
//    MPU9250_WriteRegister_Hardware(MPU9250_USER_CTRL, 0x00, 1);   // 禁用FIFO
//    MPU9250_WriteRegister_Hardware(MPU9250_FIFO_EN, 0x00, 1);     // 禁用所有FIFO
//    MPU9250_WriteRegister_Hardware(MPU9250_CONFIG, 0x06, 1);      // 恢复DLPF设置
//    MPU9250_WriteRegister_Hardware(MPU9250_SMPLRT_DIV, 0x09, 1);  // 恢复采样率
//}

//// -------------------------- 工具函数：四元数归一化 --------------------------
//static void Quaternion_Normalize(EKF_Struct *ekf) {
//    float norm = sqrt(ekf->q0*ekf->q0 + ekf->q1*ekf->q1 + ekf->q2*ekf->q2 + ekf->q3*ekf->q3);
//    if (norm < 1e-6) return;  // 避免除以零
//    ekf->q0 /= norm;
//    ekf->q1 /= norm;
//    ekf->q2 /= norm;
//    ekf->q3 /= norm;
//}

//// -------------------------- EKF初始化：初始化状态与协方差 --------------------------
//void EKF_Init(EKF_Struct *ekf) {
//    // 1. 初始化四元数（初始姿态：水平向前，无旋转）
//    ekf->q0 = 1.0f;
//    ekf->q1 = 0.0f;
//    ekf->q2 = 0.0f;
//    ekf->q3 = 0.0f;

//    // 2. 初始化陀螺仪零漂（初始为0，后续EKF自动估计）
//    ekf->gx_b = 0.0f;
//    ekf->gy_b = 0.0f;
//    ekf->gz_b = 0.0f;

//    // 3. 初始化状态协方差矩阵P（对角元素为初始不确定性，非对角为0）
//    for (int i = 0; i < 7; i++) {
//        for (int j = 0; j < 7; j++) {
//            ekf->P[i][j] = (i == j) ? 0.01f : 0.0f;  // 初始不确定性设为0.01
//        }
//    }

//    // 4. 初始化EKF噪声参数（根据实际调试调整）
//    ekf->Q_angle = 0.001f;    // 姿态过程噪声（越小越信任模型）
//    ekf->Q_gyro = 0.003f;     // 陀螺仪零漂过程噪声（越小越信任零漂稳定性）
//    ekf->R_accel = 0.01f;     // 加速度计观测噪声（越小越信任加速度计）
//    ekf->R_mag = 0.05f;       // 磁力计观测噪声（越小越信任磁力计）

//    // 5. 初始化姿态角
//    ekf->pitch = 0.0f;
//    ekf->roll = 0.0f;
//    ekf->yaw = 0.0f;
//}

//// -------------------------- EKF预测阶段：用陀螺仪更新姿态 --------------------------
//// 参数：ekf-ekf结构体，gx/gy/gz-陀螺仪角速度（°/s），dt-采样时间间隔（s）
//void EKF_Predict(EKF_Struct *ekf, float gx, float gy, float gz, float dt) {
//    // 1. 补偿陀螺仪零漂（实际角速度 = 测量值 - 零漂）
//    float gx_comp = (gx - ekf->gx_b) * DEG2RAD;  // 转换为弧度/s
//    float gy_comp = (gy - ekf->gy_b) * DEG2RAD;
//    float gz_comp = (gz - ekf->gz_b) * DEG2RAD;

//    // 2. 四元数微分方程（预测下一时刻四元数）
//    float q0_dot = 0.5f * (-ekf->q1*gx_comp - ekf->q2*gy_comp - ekf->q3*gz_comp);
//    float q1_dot = 0.5f * (ekf->q0*gx_comp + ekf->q2*gz_comp - ekf->q3*gy_comp);
//    float q2_dot = 0.5f * (ekf->q0*gy_comp + ekf->q3*gx_comp - ekf->q1*gz_comp);
//    float q3_dot = 0.5f * (ekf->q0*gz_comp + ekf->q1*gy_comp - ekf->q2*gx_comp);

//    // 3. 欧拉积分更新四元数（dt为采样间隔，需稳定）
//    ekf->q0 += q0_dot * dt;
//    ekf->q1 += q1_dot * dt;
//    ekf->q2 += q2_dot * dt;
//    ekf->q3 += q3_dot * dt;

//    // 4. 四元数归一化（避免数值漂移）
//    Quaternion_Normalize(ekf);

//    // 5. 更新状态协方差矩阵P（过程噪声Q的影响）
//    float Q[7][7] = {0};  // 过程噪声协方差矩阵
//    Q[0][0] = ekf->Q_angle; Q[1][1] = ekf->Q_angle; Q[2][2] = ekf->Q_angle; Q[3][3] = ekf->Q_angle;
//    Q[4][4] = ekf->Q_gyro;  Q[5][5] = ekf->Q_gyro;  Q[6][6] = ekf->Q_gyro;

//    // P = P + Q（简化处理，完整EKF需计算雅可比矩阵，此处为工程实用简化）
//    for (int i = 0; i < 7; i++) {
//        ekf->P[i][i] += Q[i][i];
//    }
//}

//// -------------------------- EKF更新阶段：融合加速度计+磁力计 --------------------------
//// 参数：ekf-ekf结构体，ax/ay/az-加速度计数据（g），mx/my/mz-磁力计数据（uT）
//void EKF_Update(EKF_Struct *ekf, float ax, float ay, float az, float mx, float my, float mz) {
//    // -------------------------- 步骤1：预处理观测数据（归一化） --------------------------
//    // 加速度计归一化（重力向量模长应为1g）
//    float acc_norm = sqrt(ax*ax + ay*ay + az*az);
//    if (acc_norm < 0.1f) return;  // 避免剧烈运动时加速度计失效（模长过小）
//    ax /= acc_norm; ay /= acc_norm; az /= acc_norm;

//    // 磁力计归一化（磁场向量模长接近当地地磁场强度，此处简化为归一化）
//    float mag_norm = sqrt(mx*mx + my*my + mz*mz);
//    if (mag_norm < 10.0f) return;  // 避免磁场干扰过大（模长过小）
//    mx /= mag_norm; my /= mag_norm; mz /= mag_norm;

//    // -------------------------- 步骤2：计算观测预测值（基于当前姿态） --------------------------
//    // 2.1 加速度计观测预测（当前姿态下的理论重力向量）
//    float acc_pred_x = 2.0f * (ekf->q1*ekf->q3 - ekf->q0*ekf->q2);
//    float acc_pred_y = 2.0f * (ekf->q0*ekf->q1 + ekf->q2*ekf->q3);
//    float acc_pred_z = ekf->q0*ekf->q0 - ekf->q1*ekf->q1 - ekf->q2*ekf->q2 + ekf->q3*ekf->q3;

//    // 2.2 磁力计观测预测（当前姿态下的理论磁场向量，简化为水平磁场）
//    float mag_pred_x = mx * (ekf->q0*ekf->q0 + ekf->q1*ekf->q1 - ekf->q2*ekf->q2 - ekf->q3*ekf->q3) 
//                     + my * 2.0f * (ekf->q1*ekf->q2 - ekf->q0*ekf->q3) 
//                     + mz * 2.0f * (ekf->q1*ekf->q3 + ekf->q0*ekf->q2);
//    float mag_pred_y = mx * 2.0f * (ekf->q1*ekf->q2 + ekf->q0*ekf->q3) 
//                     + my * (ekf->q0*ekf->q0 - ekf->q1*ekf->q1 + ekf->q2*ekf->q2 - ekf->q3*ekf->q3) 
//                     + mz * 2.0f * (ekf->q2*ekf->q3 - ekf->q0*ekf->q1);

//void MPU9250_Getdata_Hardware(MPU9250_Data_Struct *Datastruct)
//{
//	uint8_t DataH, DataL;								//定义数据高8位和低8位的变量
//	uint8_t mag_buf[7] = {0};
//	
//	// 加速度
//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_XOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_XOUT_L, &DataL, 1);
//	Datastruct->ACCEL_XOUT = (DataH << 8) | DataL;

//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_YOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_YOUT_L, &DataL, 1);
//	Datastruct->ACCEL_YOUT = (DataH << 8) | DataL;

//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_ZOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_ACCEL_ZOUT_L, &DataL, 1);
//	Datastruct->ACCEL_ZOUT = (DataH << 8) | DataL;

//	// 陀螺仪
//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_XOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_XOUT_L, &DataL, 1);
//	Datastruct->GYRO_XOUT = (DataH << 8) | DataL;

//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_YOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_YOUT_L, &DataL, 1);
//	Datastruct->GYRO_YOUT = (DataH << 8) | DataL;

//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_ZOUT_H, &DataH, 1);
//	MPU9250_ReadRegister_Hardware(MPU9250_GYRO_ZOUT_L, &DataL, 1);
//	Datastruct->GYRO_ZOUT = (DataH << 8) | DataL;
//	
//	//磁力计
//	MPU9250_ReadRegister_Hardware(MPU9250_EXT_SENS_DATA, mag_buf, 7);
//	printf("status 2: %d %d\n", mag_buf[0], mag_buf[1]);
//	Datastruct->MAG_XOUT = (mag_buf[1] << 8) | mag_buf[0];
//	Datastruct->MAG_YOUT = (mag_buf[3] << 8) | mag_buf[2];
//	Datastruct->MAG_ZOUT = (mag_buf[5] << 8) | mag_buf[4];
//	
//	Datastruct->MAG_XOUT = Datastruct->MAG_XOUT  * ((axa_data[0] - 128) * 0.5f / 128 + 1);
//	Datastruct->MAG_YOUT = Datastruct->MAG_YOUT  * ((axa_data[1] - 128) * 0.5f / 128 + 1);
//	Datastruct->MAG_ZOUT = Datastruct->MAG_ZOUT  * ((axa_data[2] - 128) * 0.5f / 128 + 1);
//}

//void Task_MPU9250(void *pvParameters)
//{
//	uint8_t id;
//	MPU9250_Data_Struct Dstruct;
//	
//	//硬件I2C方式
//	MPU9250_Init_Hardware();
//	
//	//获取ID
//	id = MPU9250_GetID_Hardware();

//	//显示
//	lcd_show_string(10, 30, 40, 32, 32, "ID: ", RED);
//	lcd_show_hex(60, 30, id, 2, 32, RED);
//	while(1){
//		//获取传感数据
//		MPU9250_Getdata_Hardware(&Dstruct);
//		
//		LCD_ShowSignedNum(10, 60, Dstruct.ACCEL_XOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 100, Dstruct.ACCEL_YOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 140, Dstruct.ACCEL_ZOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 180, Dstruct.GYRO_XOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 220, Dstruct.GYRO_YOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 260, Dstruct.GYRO_ZOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 300, Dstruct.MAG_XOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 340, Dstruct.MAG_YOUT, 6, 32, RED);
//		LCD_ShowSignedNum(10, 380, Dstruct.MAG_ZOUT, 6, 32, RED);
//		
//		vTaskDelay(10);
//	}
//}

//#endif
#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "./BSP/MPU9250/MPU9250.h"
#include "./BSP/MPU9250/MPU9250_Register.h"
#include "./BSP/MPU9250/MPU9250_EKF.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_tim.h"
#include "math.h"

// 添加M_PI定义（如果编译器没有提供）
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// 宏定义
#define DEG2RAD (M_PI / 180.0f)
#define RAD2DEG (180.0f / M_PI)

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



// 遥控指令结构体（预留）
typedef struct {
    float throttle;     // 油门指令 (0.0 - 1.0)
    float roll;         // 横滚指令 (-1.0 - 1.0)
    float pitch;        // 俯仰指令 (-1.0 - 1.0)
    float yaw;          // 偏航指令 (-1.0 - 1.0)
} Remote_Command;



// 全局变量
Remote_Command remote_cmd = {0};
Quadcopter_Controller quadcopter;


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

// -------------------------- NRF24L01数据接收函数（预留） --------------------------
// 这里需要根据您的NRF24L01实现来填充
void NRF24L01_Receive_Data(Remote_Command *cmd) {
    // 从NRF24L01接收数据并解析到cmd结构体
    // 这里只是一个示例，需要根据您的实际实现来修改
    /*
    uint8_t rx_data[16];
    if (NRF24L01_RxPacket(rx_data) == 0) {
        // 解析数据到cmd结构体
        memcpy(cmd, rx_data, sizeof(Remote_Command));
    }
    */
}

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
    EKF_Init(&ekf);
    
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

// -------------------------- 主控制任务 --------------------------
void Task_Quadcopter_Control(void *pvParameters) {
    MPU9250_Data_Struct mpu_data;
    float dt = 0.01f; // 10ms控制周期
    
    TickType_t prev_time = xTaskGetTickCount();
    
    while (1) {
        // 接收遥控指令（预留）
        NRF24L01_Receive_Data(&remote_cmd);
        
        // 读取传感器数据
        MPU9250_Getdata_Hardware(&mpu_data);
        
        // 转换原始数据到物理单位
        float accel_x = mpu_data.ACCEL_XOUT * 16.0f / 32768.0f; // ±16g范围
        float accel_y = mpu_data.ACCEL_YOUT * 16.0f / 32768.0f;
        float accel_z = mpu_data.ACCEL_ZOUT * 16.0f / 32768.0f;
        
        float gyro_x = mpu_data.GYRO_XOUT * 2000.0f / 32768.0f; // ±2000°/s范围
        float gyro_y = mpu_data.GYRO_YOUT * 2000.0f / 32768.0f;
        float gyro_z = mpu_data.GYRO_ZOUT * 2000.0f / 32768.0f;
        
        float mag_x = mpu_data.MAG_XOUT; // 需要根据磁力计规格转换
        float mag_y = mpu_data.MAG_YOUT;
        float mag_z = mpu_data.MAG_ZOUT;
        
        // EKF预测步骤
        EKF_Predict(&ekf, gyro_x, gyro_y, gyro_z, dt);
        
        // EKF更新步骤
        EKF_Update(&ekf, accel_x, accel_y, accel_z, mag_x, mag_y, mag_z);
        
        // 四轴控制更新
        Quadcopter_Update(&quadcopter, &ekf, &remote_cmd, dt);
        
        // 等待下一个控制周期
        vTaskDelayUntil(&prev_time, pdMS_TO_TICKS(dt * 1000));
    }
}

void Task_MPU9250(void *pvParameters)
{
    uint8_t id;
    MPU9250_Data_Struct Dstruct;
    
    //硬件I2C方式
    MPU9250_Init_Hardware();
    
    //获取ID
    id = MPU9250_GetID_Hardware();

    //显示
    lcd_show_string(10, 30, 40, 32, 32, "ID: ", RED);
    lcd_show_hex(60, 30, id, 2, 32, RED);
    
    // 创建控制任务
    //xTaskCreate(Task_Quadcopter_Control, "QuadControl", 256, NULL, 3, NULL);
    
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
        LCD_ShowSignedNum(200, 60, (int16_t)(ekf.roll * 100), 6, 32, RED);
        LCD_ShowSignedNum(200, 100, (int16_t)(ekf.pitch * 100), 6, 32, RED);
        LCD_ShowSignedNum(200, 140, (int16_t)(ekf.yaw * 100), 6, 32, RED);
        
        vTaskDelay(10);
    }
}

#endif

