#include "./BSP/SPI/myspi.h"
#include "./BSP/NRF24L01/NRF24L01.h"
#include "./BSP/NRF24L01/NRF24L01_Register.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/KEY/key.h"
#include "./SYSTEM/delay/delay.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "stm32f4xx_hal_spi.h"
#include "semphr.h"
#include "task.h"
#include "queue.h"
#include "event_groups.h"

//任务句柄
TaskHandle_t            Task_NRF24L01_Send_Handler;  					/* 发送任务句柄 */
TaskHandle_t            Task_NRF24L01_Recv_Handler;  					/* 接收任务句柄 */
TaskHandle_t 						Task_NRF24L01_Event_Handler;         	/* 事件任务句柄 */

// 定义队列
//QueueHandle_t xControlQueue;     // 控制指令队列
//QueueHandle_t xStatusQueue;      // 状态信息队列
//QueueHandle_t xBurstQueue;       // 突发数据队列

// 定义数据结构
typedef struct {
    uint8_t data[4];             // 数据缓冲区
    TickType_t timestamp;        // 时间戳
} RF_Packet_t;

// 全局互斥锁和信号量
SemaphoreHandle_t xSPIMutex;           // SPI操作互斥锁

// 事件标志定义
#define NRF24_EVENT_RX_READY    (1 << 0)  // 接收就绪事件
#define NRF24_EVENT_TX_SUCCESS  (1 << 1)  // 发送成功事件
#define NRF24_EVENT_TX_MAXRT    (1 << 2)  // 重传超限事件

// 全局事件组和任务通知句柄
EventGroupHandle_t xNrfEvents;           // 事件组句柄

// 任务句柄
TaskHandle_t xRecvTaskHandle = NULL;
TaskHandle_t xSendTaskHandle = NULL;

//全局模式
static uint8_t mode;


#define NRF24L01_SPI_GPIO_PORT GPIOB

#define NRF24L01_IRQ_GPIO_PIN     GPIO_PIN_8
#define NRF24L01_SPI_CE_GPIO_PIN   GPIO_PIN_9
#define NRF24L01_SPI_CSN_GPIO_PIN  GPIO_PIN_12
#define NRF24L01_SPI_SCK_GPIO_PIN  GPIO_PIN_13
#define NRF24L01_SPI_MISO_GPIO_PIN GPIO_PIN_14
#define NRF24L01_SPI_MOSI_GPIO_PIN GPIO_PIN_15


#define NRF24L01_IRQN             EXTI9_5_IRQn
#define NRF24L01_IRQ_HANDLER      EXTI9_5_IRQHandler

SPI_PinConfigTypeDef NRF24L01_GPIO_Struct;

// 通信地址
uint8_t Rx_P0_Address[5] = {0x11, 0x22, 0x33, 0x44, 0x55};  // 常规接收地址
uint8_t Rx_P1_Address[5] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE};  // 突发接收地址
uint8_t Tx_Address[5] = {0x11, 0x22, 0x33, 0x44, 0x55};     // 发送地址

#define RX_P0_PAYLOAD_WIDTH 4    // 常规通信数据长度
#define RX_P1_PAYLOAD_WIDTH 4    // 突发通信数据长度

// 状态统计
volatile uint16_t g_SendSuccessCount = 0;
volatile uint16_t g_SendFailedCount = 0;
volatile uint16_t g_ReceiveSuccessCount = 0;
volatile uint16_t g_ReceiveFailedCount = 0;
volatile uint16_t g_BurstCount = 0;

// 显示缓冲区
char g_szDisplayBuf[32];

void NRF24L01_Init(void)
{
    uint8_t data;
    
    // 初始化引脚
    NRF24L01_GPIO_Struct.GPIO_Port = NRF24L01_SPI_GPIO_PORT;
    NRF24L01_GPIO_Struct.CE_GPIO_Pin = NRF24L01_SPI_CE_GPIO_PIN;
    NRF24L01_GPIO_Struct.CSN_GPIO_Pin = NRF24L01_SPI_CSN_GPIO_PIN;
    NRF24L01_GPIO_Struct.SCK_GPIO_Pin = NRF24L01_SPI_SCK_GPIO_PIN;
    NRF24L01_GPIO_Struct.MISO_GPIO_Pin = NRF24L01_SPI_MISO_GPIO_PIN;
    NRF24L01_GPIO_Struct.MOSI_GPIO_Pin = NRF24L01_SPI_MOSI_GPIO_PIN;    
    NRF24L01_GPIO_Struct.IRQ_GPIO_PIN = NRF24L01_IRQ_GPIO_PIN;
    
    MySPI_Init(&NRF24L01_GPIO_Struct);
    
    // 创建互斥锁
    xSPIMutex = xSemaphoreCreateMutex();
    
//    // 创建队列
//    xControlQueue = xQueueCreate(10, sizeof(RF_Packet_t));
//    xStatusQueue = xQueueCreate(5, sizeof(RF_Packet_t)); 
//    xBurstQueue = xQueueCreate(5, sizeof(RF_Packet_t));

		//创建事件组
		xNrfEvents = xEventGroupCreate();
    
    // 初始化中断引脚
    GPIO_InitTypeDef Gpio_Init_Struct;
    Gpio_Init_Struct.Pin = NRF24L01_GPIO_Struct.IRQ_GPIO_PIN;
    Gpio_Init_Struct.Mode = GPIO_MODE_IT_FALLING;
    Gpio_Init_Struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(NRF24L01_GPIO_Struct.GPIO_Port, &Gpio_Init_Struct);
    
    // 配置中断优先级
		HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);	
    HAL_NVIC_SetPriority(NRF24L01_IRQN, 6, 0);
    HAL_NVIC_EnableIRQ(NRF24L01_IRQN);
        
    // 默认引脚状态
    MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);

//软件SPI
#ifdef MYSPI_SW		
    MySPI_W_SCK(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    MySPI_W_MOSI(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET); 
#endif   

    // 模块初始化
    data = 0x08;  // CRC使能, 16位CRC, 电源开启
    NRF24L01_Write_Register(NRF24L01_CONFIG, &data, 1);
    
    data = 0x03;  // 开启通道0和通道1的自动应答
    NRF24L01_Write_Register(NRF24L01_EN_AA, &data, 1);
    
    data = 0x03;  // 使能通道0和通道1的地址
    NRF24L01_Write_Register(NRF24L01_EN_RXADDR, &data, 1);
    
    data = 0x03;  // 设置地址宽度为5字节
    NRF24L01_Write_Register(NRF24L01_SETUP_AW, &data, 1);
    
    data = 0x23;  // 设置自动重传，超时250us，次数为3次
    NRF24L01_Write_Register(NRF24L01_SETUP_RETR, &data, 1);
    
    data = 0x02;  // 设置频道为2.402GHz
    NRF24L01_Write_Register(NRF24L01_RF_CH, &data, 1);
    
    data = 0x0E;  // 设置速率和功率,2Mbps速度，0dBM功率
    NRF24L01_Write_Register(NRF24L01_RF_SETUP, &data, 1);
    
    // 配置接收地址
    NRF24L01_Write_Register(NRF24L01_RX_ADDR_P0, Rx_P0_Address, 5);
    NRF24L01_Write_Register(NRF24L01_RX_ADDR_P1, Rx_P1_Address, 5);
    
    // 配置payload长度
    data = RX_P0_PAYLOAD_WIDTH;
    NRF24L01_Write_Register(NRF24L01_RX_PW_P0, &data, 1);
    data = RX_P1_PAYLOAD_WIDTH;
    NRF24L01_Write_Register(NRF24L01_RX_PW_P1, &data, 1);
    
    // 清除状态标志位
    data = 0x70;
    NRF24L01_Write_Register(NRF24L01_STATUS, &data, 1);
    
    // 清空FIFO
    NRF24L01_Flush_Rx();
    NRF24L01_Flush_Tx();
    
    // 默认进入接收模式
    NRF24L01_Mode_Change(NRF24L01_MODE_RX);
}

// 写寄存器
void NRF24L01_Write_Register(uint8_t RegAddress, uint8_t *Data, uint8_t Count)
{
    uint8_t i;
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令和地址
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_W_REGISTER | RegAddress);
    
    // 发送数据
    for(i = 0; i < Count; i++)
    {
        MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, Data[i]);
    }
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
}

// 读寄存器
void NRF24L01_Read_Reigster(uint8_t RegAddress, uint8_t *Data, uint8_t Count)
{
    uint8_t i;
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令和地址
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_R_REGISTER | RegAddress);
    
    // 读取数据
    for(i = 0; i < Count; i++)
    {
        Data[i] = MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, 0xFF);
    }
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
}

// 写发送数据
void NRF24L01_Write_Payload(uint8_t *Data, uint8_t Count)
{
    uint8_t i;
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_W_TX_PAYLOAD);
    
    // 发送数据
    for(i = 0; i < Count; i++)
    {
        MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, Data[i]);
    }
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
}

// 读接收数据
void NRF24L01_Read_Payload(uint8_t *Data, uint8_t Count)
{
    uint8_t i;
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_R_RX_PAYLOAD);
    
    // 读取数据
    for(i = 0; i < Count; i++)
    {
        Data[i] = MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, 0xFF);
    }
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
}

// 清空接收FIFO
void NRF24L01_Flush_Rx(void)
{   
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_FLUSH_RX);
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
}

// 清空发送FIFO
void NRF24L01_Flush_Tx(void)
{ 
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 发送命令
    MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_FLUSH_TX);
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
    
}

// 获取状态
uint8_t NRF24L01_Get_Status(void)
{
    uint8_t Status;
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 读取状态
    Status = MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_NOP);
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
    
    return Status;
}

//中断中获取状态
uint8_t NRF24L01_Get_Status_ISR(void)
{
    uint8_t Status;
    
    xSemaphoreTake(xSPIMutex, portMAX_DELAY);
    
    // 选择从机
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
    
    // 读取状态
    Status = MySPI_Swap_Byte(&NRF24L01_GPIO_Struct, NRF24L01_NOP);
    
    // 取消从机选择
    MySPI_W_CSN(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
    
    xSemaphoreGive(xSPIMutex);
    
    return Status;
}

// 安全模式切换
void NRF24L01_Mode_Change(NRF24L01_MODE_ENUM Mode)
{
    uint8_t config;
    
    // 读取当前配置
    NRF24L01_Read_Reigster(NRF24L01_CONFIG, &config, 1);
    
    switch (Mode)
    {
        case NRF24L01_MODE_POWERDOWN:
            config &= ~0x02;  // PWR_UP位置0
            NRF24L01_Write_Register(NRF24L01_CONFIG, &config, 1);
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET); 
						mode = NRF24L01_MODE_POWERDOWN;
            break;
        
        case NRF24L01_MODE_STANDBYI:
            config |= 0x02;   // PWR_UP位置1
            NRF24L01_Write_Register(NRF24L01_CONFIG, &config, 1);
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
						mode = NRF24L01_MODE_STANDBYI;
            break;
        
        case NRF24L01_MODE_TX:
            // 确保CE为低
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
            
            // 配置为发送模式
            config |= 0x02;   // PWR_UP位置1
            config &= ~0x01;  // PRIM_RX置0
            NRF24L01_Write_Register(NRF24L01_CONFIG, &config, 1);
				
            // 设置CE为高，启动发送
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
						delay_us(130);
						mode = NRF24L01_MODE_TX;
            break;
        
        case NRF24L01_MODE_RX:
            // 确保CE为低
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_RESET);
            
            // 配置为接收模式
            config |= 0x02;   // PWR_UP位置1
            config |= 0x01;   // PRIM_RX置1
            NRF24L01_Write_Register(NRF24L01_CONFIG, &config, 1);
            
            // 清空FIFO
            NRF24L01_Flush_Rx();
            
            // 设置CE为高，启动接收
            MySPI_W_CE(&NRF24L01_GPIO_Struct, GPIO_PIN_SET);
						delay_us(130);
						mode = NRF24L01_MODE_RX;
            break;
        
        default:
            break;
    }
}

// 接收数据函数
uint8_t NRF24L01_RF_Recieve(uint8_t *Payload, uint8_t Count)
{
    uint8_t Config;

    NRF24L01_Read_Reigster(NRF24L01_CONFIG, &Config, 1);
    
    // 检查模块状态
    if ((Config & 0x02) == 0x00)  // 检查电源状态
    {
        return NRF24L01_RX_ABNORMAL;
    }
    
		// 读取接收数据
		NRF24L01_Read_Payload(Payload, Count);

    return NRF24L01_RX_SUCCESS;
}

// 发送数据函数
uint8_t NRF24L01_RF_Send(uint8_t *Data, uint8_t Count)
{
    //uint8_t Status;
    uint8_t Flag = NRF24L01_TX_NONE;
		//uint8_t status;
    
    // 配置发送地址
    NRF24L01_Write_Register(NRF24L01_TX_ADDR, Tx_Address, sizeof(Tx_Address));
    
    // 写入发送数据
    NRF24L01_Write_Payload(Data, Count);
	
		// 切换到发送模式
		NRF24L01_Mode_Change(NRF24L01_MODE_TX);
    
    return Flag;
}

// 发送任务（修复LCD显示问题）
void Task_NRF24L01_Send(void *pvParameters)
{
    uint8_t KeyNum;                   // 按键值
    //uint8_t SendFlag = 0;             // 发送状态标志
    RF_Packet_t TxPacket;             // 发送数据包
    //char displayBuffer[32];           // 显示缓冲区
	  EventBits_t sendBits;

    // 初始化发送数据
    TxPacket.data[0] = 0x01;
    TxPacket.data[1] = 0x02;
    TxPacket.data[2] = 0x03;
    TxPacket.data[3] = 0x04;
		printf("start while\n");

    while (1)
    {
        // 读取按键
        KeyNum = key_scan(0);

        if (KeyNum == KEY0_PRES)
        {
            // 更新发送数据
            TxPacket.data[0]++;
            TxPacket.data[1]++;
            TxPacket.data[2]++;
            TxPacket.data[3]++;
            				
						printf("start send\n");
					
						if (xSemaphoreTake(xSPIMutex, pdMS_TO_TICKS(10)) == pdTRUE)
						{
							//发送完成后
							NRF24L01_RF_Send(TxPacket.data, sizeof(TxPacket.data));
							 
							printf("send wait isr\n");
							// 等待发送成功或重传超限事件
							sendBits = xEventGroupWaitBits(
									xNrfEvents,
									NRF24_EVENT_TX_SUCCESS | NRF24_EVENT_TX_MAXRT,
									pdTRUE,  // 接收到后清除标志
									pdFALSE, // 任一事件触发即可
									pdMS_TO_TICKS(5)  // 超时时间
							);
							
							printf("send change rx mode\n");
							
							//接收到中断后立马更改接收模式，然后慢慢处理返回的数据
							NRF24L01_Mode_Change(NRF24L01_MODE_RX);
							
							printf("send isr if else\n");
							if (sendBits & NRF24_EVENT_TX_SUCCESS)
							{
									// 处理发送成功
									printf("Data sent successfully\n");
									// 更新发送成功统计...
							}
							else if (sendBits & NRF24_EVENT_TX_MAXRT)
							{
									// 处理重传超限
									printf("Maximum retransmissions reached\n");
									// 清空发送FIFO并切换回接收模式


									// 更新发送失败统计...
							}
							else
							{
									// 处理超时
									printf("Send timeout\n");
							}
							printf("send flush tx\n");
							//不管怎样，发送完成后清除发送通道
							NRF24L01_Flush_Tx();
							
							//释放锁
							xSemaphoreGive(xSPIMutex);	
						}
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


// 接收任务
void Task_NRF24L01_Recv(void *pvParameters)
{
    char displayBuffer[16];
    uint8_t rxData[4];
    EventBits_t receivedBits;
    
		printf("recv task mode %d\n", mode);
    while (mode == NRF24L01_MODE_RX)
    {
			printf("recv task event\n");
        // 等待接收就绪事件
        receivedBits = xEventGroupWaitBits(
            xNrfEvents,
            NRF24_EVENT_RX_READY,
            pdTRUE,  // 接收到后清除标志
            pdFALSE, // 不需要等待所有标志
            portMAX_DELAY
        );
			printf("recv event check\n");
				 
				if (receivedBits & NRF24_EVENT_RX_READY)
        {
					printf("recv data start\n");
            // 读取接收数据
            if (xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE)
            {
                if (NRF24L01_RF_Recieve(rxData, RX_P0_PAYLOAD_WIDTH) == NRF24L01_RX_SUCCESS)
                
								NRF24L01_Flush_Rx();  // 清空接收FIFO
                xSemaphoreGive(xSPIMutex);
            }
            
            // 处理接收到的数据（根据实际需求实现）
						snprintf((char*)displayBuffer, sizeof(displayBuffer), 
															"%02X %02X %02X %02X", 
															rxData[0], rxData[1], rxData[2], rxData[3]);
						printf("recv payload %s\n", displayBuffer);

//											
//						lcd_show_string(80, 130, 200, 24, 24, displayBuffer, BLUE);
//						
//						g_ReceiveFailedCount++;
//            
            // 更新接收统计等操作...
				}
				 vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// 事件更新任务
void Task_NRF24L01_Event(void *pvParameters)
{
		uint8_t status;
    uint32_t notificationValue;
	
		// 显示初始化（明确区域范围，便于后续清除）
    lcd_show_string(10, 10, 220, 32, 32, "T:000-000-0", RED);      // 发送统计（x:10,y:10,宽220,高32）
    lcd_show_string(10, 50, 200, 24, 24, "TxData: 00 00 00 00", GREEN);  // 发送数据（x:10,y:50,宽200,高24）
    lcd_show_string(10, 90, 220, 32, 32, "R:000-000-0", BLUE);     // 接收统计（x:10,y:90,宽220,高32）
    lcd_show_string(10, 130, 200, 24, 24, "RxData: 00 00 00 00", GREEN); // 接收数据（x:10,y:130,宽200,高24）
    lcd_show_string(10, 170, 200, 24, 24, "KEY0:Send ", BLACK); // 操作提示
	
    while (1)
    {
        // 等待中断发送的任务通知
        if (xTaskNotifyWait(0x00, 0xFFFFFFFF, &notificationValue, portMAX_DELAY) == pdTRUE)
        {
            // 获取互斥锁，安全读取详细状态
            if (xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE)
            {
                // 读取状态寄存器
                status = NRF24L01_Get_Status();
                
                // 根据状态设置相应的事件标志
                if (status & NRF24L01_RX_DR)
                {
                    // 接收就绪事件
                    xEventGroupSetBits(xNrfEvents, NRF24_EVENT_RX_READY);
                }
                if (status & NRF24L01_TX_DS)
                {
                    // 发送成功事件
                    xEventGroupSetBits(xNrfEvents, NRF24_EVENT_TX_SUCCESS);
                }
                if (status & NRF24L01_MASK_MAX_RT)
                {
                    // 重传超限事件
                    xEventGroupSetBits(xNrfEvents, NRF24_EVENT_TX_MAXRT);
                }
                
                // 清除nRF24L01的中断标志
								printf("flush status flags\n");
								status |= 0x70;
								//发送接收任务中断处理完成后可获得锁，清中断
								NRF24L01_Write_Register(NRF24L01_STATUS, &status, 1);
								
								xSemaphoreGive(xSPIMutex);

            }
        }
				
				vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// 中断服务函数
void NRF24L01_IRQ_HANDLER()
{
    HAL_GPIO_EXTI_IRQHandler(NRF24L01_IRQ_GPIO_PIN);
}

// 中断回调函数
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == NRF24L01_IRQ_GPIO_PIN)
    {
				BaseType_t xHigherPriorityTaskWoken = pdFALSE;
			
			 // 向事件任务发送通知
        vTaskNotifyGiveFromISR(Task_NRF24L01_Event_Handler, &xHigherPriorityTaskWoken);
    }
}



