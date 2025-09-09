
#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "./BSP/LCD/lcd.h"
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_adc.h"
#include "stm32f4xx_hal_dma.h"
#include "stm32f4xx_hal_tim.h"
#include "./BSP/HW504/HW504.h"
#include "./BSP/IMU/IMU.h"

TIM_HandleTypeDef htim2;  // 定时器2用于触发ADC


// 全局变量
Remote_Command remote_cmd = {0};

// HW504 引脚定义
#define HW504_ADC_INT             ADC3
#define HW504_ADC3_CLK_ENABLE()   do { __HAL_RCC_ADC3_CLK_ENABLE(); } while(0)
#define HW504_GPIO_PORT           GPIOF
#define HW504_VRX_GPIO_PIN        GPIO_PIN_4
#define HW504_VRY_GPIO_PIN        GPIO_PIN_3
#define HW504_SW_GPIO_PIN         GPIO_PIN_5
#define HW504_GPIO_CLK_ENABLE()   do { __HAL_RCC_GPIOF_CLK_ENABLE(); } while(0)

// 引脚对应的转换通道
#define HW504_VRX_ADC_CHANNEL     14
#define HW504_VRY_ADC_CHANNEL     9

// 转换顺序
#define HW504_VRX_ADC_RANK        1
#define HW504_VRY_ADC_RANK        2

// 通道数量
#define HW504_CH_NUM              2

// DMA 配置
#define HW504_DMA_INT             DMA2_Stream0
#define HW504_DMA_CH              DMA_CHANNEL_2

// 摇杆参数
#define JOYSTICK_MIDDLE           2048  // 12位ADC的中位值
#define DEAD_ZONE                 50    // 死区阈值
#define ACTIVITY_THRESHOLD        100   // 活动检测阈值

// ADC 采样时间
#define HW504_ADC_SAMPLETIME      ADC_SAMPLETIME_480CYCLES

// 全局变量
ADC_HandleTypeDef hadc3;
DMA_HandleTypeDef hdma_adc3;

uint16_t adc_data[2];  // ADC 数据缓冲区

//IMU 队列
extern QueueHandle_t remote_cmd_queue;

// 摇杆状态结构体
typedef struct {
    int16_t x;
    int16_t y;
    uint8_t button;
    uint8_t is_active;
    uint32_t last_activity;
} JoystickState;

JoystickState joystick = {0};


JoystickMode current_mode = JOYSTICK_SLEEP;

TaskHandle_t Task_HW504_Task_Handler;  /* 任务句柄 */


/**
 * @brief 初始化定时器2用于ADC触发
 */
void HW504_Init_Timer2(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    
    // 使能TIM2时钟
    __HAL_RCC_TIM2_CLK_ENABLE();
    
    // 配置定时器2
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 8400 - 1;           // 84MHz/8400 = 10kHz
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 100 - 1;               // 10kHz/100 = 100Hz
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
    {
        printf("error\n");;
    }
    
    // 配置时钟源
    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
    {
        printf("error\n");;
    }
    
    // 配置主模式输出
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
    {
        printf("error\n");;
    }
}

/**
 * @brief HW504 硬件初始化
 */
void HW504_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    ADC_ChannelConfTypeDef sConfig = {0};
    
    // 使能时钟
    HW504_GPIO_CLK_ENABLE();
    HW504_ADC3_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();
    
    // 配置模拟输入引脚
    GPIO_InitStruct.Pin = HW504_VRX_GPIO_PIN | HW504_VRY_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(HW504_GPIO_PORT, &GPIO_InitStruct);
    
    // 配置数字输入引脚（按钮）
    GPIO_InitStruct.Pin = HW504_SW_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(HW504_GPIO_PORT, &GPIO_InitStruct);
    
    // 初始化定时器2用于ADC触发
    HW504_Init_Timer2();
    
    // 配置 DMA
    hdma_adc3.Instance = HW504_DMA_INT;
    hdma_adc3.Init.Channel = HW504_DMA_CH;
    hdma_adc3.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc3.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc3.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc3.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc3.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma_adc3.Init.Mode = DMA_CIRCULAR;
    hdma_adc3.Init.Priority = DMA_PRIORITY_MEDIUM;
    hdma_adc3.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    
    if (HAL_DMA_Init(&hdma_adc3) != HAL_OK)
    {
        printf("error\n");;
    }
    
    __HAL_LINKDMA(&hadc3, DMA_Handle, hdma_adc3);
    
    // 配置 ADC
    hadc3.Instance = HW504_ADC_INT;
    hadc3.Init.ClockPrescaler = ADC_CLOCKPRESCALER_PCLK_DIV4;
    hadc3.Init.Resolution = ADC_RESOLUTION_12B;
    hadc3.Init.ScanConvMode = ENABLE;
    hadc3.Init.ContinuousConvMode = DISABLE; // 禁用连续转换，使用外部触发
    hadc3.Init.DiscontinuousConvMode = DISABLE;
    hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
    hadc3.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO; // 使用定时器2触发
    hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc3.Init.NbrOfConversion = HW504_CH_NUM;
    hadc3.Init.DMAContinuousRequests = ENABLE;
    hadc3.Init.EOCSelection = ADC_EOC_SEQ_CONV;
    
    if (HAL_ADC_Init(&hadc3) != HAL_OK)
    {
        printf("error\n");;
    }
    
    // 配置 ADC 通道
    sConfig.Channel = HW504_VRX_ADC_CHANNEL;
    sConfig.Rank = HW504_VRX_ADC_RANK;
    sConfig.SamplingTime = HW504_ADC_SAMPLETIME;
    
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("error\n");;
    }
    
    sConfig.Channel = HW504_VRY_ADC_CHANNEL;
    sConfig.Rank = HW504_VRY_ADC_RANK;
    
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("error\n");
    }
    
    // 初始状态为休眠
    current_mode = JOYSTICK_SLEEP;
    HW504_EnableADC(0);
}

/**
 * @brief 处理摇杆数据
 */
void HW504_ProcessData(void)
{
    // 转换为有符号值，以中位点为0
    joystick.x = (int16_t)adc_data[0] - JOYSTICK_MIDDLE;
    joystick.y = (int16_t)adc_data[1] - JOYSTICK_MIDDLE;
    
    // 应用死区过滤
    if(abs(joystick.x) < DEAD_ZONE) joystick.x = 0;
    if(abs(joystick.y) < DEAD_ZONE) joystick.y = 0;
    
    // 检查是否有有效活动
    uint16_t activity = abs(joystick.x) + abs(joystick.y);
    joystick.is_active = (activity > ACTIVITY_THRESHOLD);
    
    if(joystick.is_active)
    {
        joystick.last_activity = HAL_GetTick();
    }
    
    // 读取按钮状态
    joystick.button = (HAL_GPIO_ReadPin(HW504_GPIO_PORT, HW504_SW_GPIO_PIN) == GPIO_PIN_RESET);
}

/**
 * @brief 更新摇杆状态机
 */
void HW504_UpdateStateMachine(void)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t inactive_time = current_time - joystick.last_activity;
    
    switch(current_mode)
    {
        case JOYSTICK_SLEEP:
            // 检查按钮是否按下唤醒，或者强制唤醒进行初始检测
            if(joystick.button || inactive_time > 1000) // 1秒后强制检测一次
            {
                current_mode = JOYSTICK_IDLE;
                HW504_EnableADC(1);
                HW504_AdjustSamplingRate(current_mode);
                printf("Joystick wake up\n");
                joystick.last_activity = current_time; // 重置活动时间
            }
            break;
            
        case JOYSTICK_IDLE:
            // 检查是否有活动
            if(joystick.is_active || joystick.button)
            {
                current_mode = JOYSTICK_ACTIVE;
                HW504_AdjustSamplingRate(current_mode);
                printf("Joystick active\n");
                joystick.last_activity = current_time;
            }
            // 检查是否超时进入休眠
            else if(inactive_time > 5000) // 5秒无活动
            {
                current_mode = JOYSTICK_SLEEP;
                HW504_EnableADC(0);
                printf("Joystick sleep\n");
            }
            break;
            
        case JOYSTICK_ACTIVE:
            // 检查是否无活动
            if(!joystick.is_active && !joystick.button)
            {
                if(inactive_time > 1000) // 1秒无活动
                {
                    current_mode = JOYSTICK_IDLE;
                    HW504_AdjustSamplingRate(current_mode);
                    printf("Joystick idle\n");
                }
            }
            else
            {
                joystick.last_activity = current_time;
            }
            break;
    }
}

/**
 * @brief 启用/禁用 ADC 采集
 * @param enable: 1-启用, 0-禁用
 */
void HW504_EnableADC(uint8_t enable)
{
    if(enable)
    {
        // 启动定时器2
        HAL_TIM_Base_Start(&htim2);
        
        // 启动 DMA 传输
        HAL_ADC_Start_DMA(&hadc3, (uint32_t*)adc_data, HW504_CH_NUM);
    }
    else
    {
        // 停止 DMA 传输
        HAL_ADC_Stop_DMA(&hadc3);
        
        // 停止定时器2
        HAL_TIM_Base_Stop(&htim2);
    }
}

/**
 * @brief 调整采样率
 * @param mode: 当前模式
 */
void HW504_AdjustSamplingRate(JoystickMode mode)
{
    uint32_t prescaler, period;
    
    switch(mode)
    {
        case JOYSTICK_SLEEP:
            // 已停止ADC，无需调整
            return;
            
        case JOYSTICK_IDLE:
            // 设置低频采样 (10Hz)
            prescaler = 8400 - 1;  // 84MHz/8400 = 10kHz
            period = 1000 - 1;     // 10kHz/1000 = 10Hz
            break;
            
        case JOYSTICK_ACTIVE:
            // 设置高频采样 (100Hz)
            prescaler = 8400 - 1;  // 84MHz/8400 = 10kHz
            period = 100 - 1;      // 10kHz/100 = 100Hz
            break;
            
        default:
            return;
    }
    
    // 停止定时器
    HAL_TIM_Base_Stop(&htim2);
    
    // 更新定时器配置
    htim2.Instance->PSC = prescaler;
    htim2.Instance->ARR = period;
    
    // 重新初始化定时器
    HAL_TIM_Base_Init(&htim2);
    
    // 重新启动定时器
    HAL_TIM_Base_Start(&htim2);
}

/**
 * @brief HW504 任务函数
 */
void Task_HW504(void *pvParameters)
{
    char x_str[24], y_str[24], btn_str[24], mode_str[24];
    
    // 初始化硬件
    printf("Initializing HW504 Joystick...\n");
    HW504_Init();
    lcd_show_string(10, 30, 200, 32, 32, "HW504 Init", RED);
    
    // 初始状态
    current_mode = JOYSTICK_SLEEP;
    joystick.last_activity = HAL_GetTick();
    
    printf("Joystick initialized. Current mode: SLEEP\n");
    
    while (1)
    {
        // 处理摇杆数据
        HW504_ProcessData();
        
        // 更新状态机
        HW504_UpdateStateMachine();
        
        // 显示数据
        sprintf(x_str, "X: %4d", joystick.x);
        sprintf(y_str, "Y: %4d", joystick.y);
        sprintf(btn_str, "BTN: %s", joystick.button ? "ON " : "OFF");
        
        switch(current_mode)
        {
            case JOYSTICK_SLEEP: sprintf(mode_str, "Mode: SLEEP"); break;
            case JOYSTICK_IDLE: sprintf(mode_str, "Mode: IDLE"); break;
            case JOYSTICK_ACTIVE: sprintf(mode_str, "Mode: ACTIVE"); break;
        }
        
        lcd_show_string(10, 70, 200, 32, 32, x_str, RED);
        lcd_show_string(10, 110, 200, 32, 32, y_str, RED);
        lcd_show_string(10, 150, 200, 32, 32, btn_str, RED);
        lcd_show_string(10, 190, 200, 32, 32, mode_str, RED);
        
        // 调试输出
        printf("X: %4d, Y: %4d, BTN: %s, Mode: %d\n", 
               joystick.x, joystick.y, 
               joystick.button ? "ON" : "OFF", 
               current_mode);
        
        // 根据当前模式调整延迟
        switch(current_mode)
        {
            case JOYSTICK_SLEEP:
                vTaskDelay(1000); // 休眠模式下长时间延迟
                break;
                
            case JOYSTICK_IDLE:
                vTaskDelay(100); // 空闲模式下中等延迟
                break;
                
            case JOYSTICK_ACTIVE:
                vTaskDelay(10); // 活动模式下短延迟
                break;
        }
    }
}

/**
 * @brief ADC 和 DMA 初始化 MSP回调
 */
void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == HW504_ADC_INT)
    {
        // 已在上面的HW504_Init_Hardware中初始化
    }
}

/**
 * @brief DMA 初始化 MSP回调
 */
void HAL_DMA_MspInit(DMA_HandleTypeDef* hdma)
{
    if(hdma->Instance == HW504_DMA_INT)
    {
        // 已在上面的HW504_Init_Hardware中初始化
    }
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    // 空实现，无需任何代码（若后续使用注入通道，可在此添加逻辑）
    UNUSED(hadc); // 避免“未使用参数”的编译警告（可选）
}



