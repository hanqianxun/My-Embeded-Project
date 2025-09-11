#include "./SYSTEM/delay/delay.h"
#include "./BSP/IIC/myiic.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"
#include "queue.h"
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
extern QueueHandle_t remote_cmd_queue;

// HW504 硬件定义
#define HW504_ADC_INT             ADC3
#define HW504_ADC3_CLK_ENABLE()   do { __HAL_RCC_ADC3_CLK_ENABLE(); } while(0)
#define HW504_GPIO_PORT           GPIOF
#define HW504_LEFT_VRX_GPIO_PIN   GPIO_PIN_4
#define HW504_LEFT_VRY_GPIO_PIN   GPIO_PIN_3
#define HW504_LEFT_SW_GPIO_PIN    GPIO_PIN_5
#define HW504_RIGHT_VRX_GPIO_PIN  GPIO_PIN_6
#define HW504_RIGHT_VRY_GPIO_PIN  GPIO_PIN_7
#define HW504_RIGHT_SW_GPIO_PIN   GPIO_PIN_8
#define HW504_GPIO_CLK_ENABLE()   do { __HAL_RCC_GPIOF_CLK_ENABLE(); } while(0)

// 摇杆对应ADC通道
#define HW504_LEFT_VRX_ADC_CHANNEL    14  // 左摇杆X
#define HW504_LEFT_VRY_ADC_CHANNEL    9   // 左摇杆Y
#define HW504_RIGHT_VRX_ADC_CHANNEL   15  // 右摇杆X
#define HW504_RIGHT_VRY_ADC_CHANNEL   8   // 右摇杆Y

// 转换顺序
#define HW504_LEFT_VRX_RANK   1
#define HW504_LEFT_VRY_RANK   2
#define HW504_RIGHT_VRX_RANK  3
#define HW504_RIGHT_VRY_RANK  4

// 通道数量
#define HW504_CH_NUM          4

// DMA 定义
#define HW504_DMA_INT         DMA2_Stream0
#define HW504_DMA_CH          DMA_CHANNEL_2

// 摇杆参数
#define JOYSTICK_MIDDLE       2048  // 12位ADC中间值
#define DEAD_ZONE             50    // 死区值
#define ACTIVITY_THRESHOLD    100   // 活动阈值
#define ADC_MAX_VALUE         4095  // ADC最大值

// ADC 采样时间
#define HW504_ADC_SAMPLETIME  ADC_SAMPLETIME_480CYCLES

// 全局变量
ADC_HandleTypeDef hadc3;
DMA_HandleTypeDef hdma_adc3;
uint16_t adc_data[4];  // ADC数据缓冲区：[左X, 左Y, 右X, 右Y]
DualJoystickState dual_joystick = {0};
TaskHandle_t Task_HW504_Task_Handler;

/**
 * @brief 初始化定时器2用于ADC触发
 */
void HW504_Init_Timer2(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    
    __HAL_RCC_TIM2_CLK_ENABLE();
    
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 8400 - 1;           // 84MHz/8400 = 10kHz
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 100 - 1;               // 10kHz/100 = 100Hz
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
    {
        printf("TIM2 init error\n");
    }
    
    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
    {
        printf("TIM2 clock config error\n");
    }
    
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
    {
        printf("TIM2 master config error\n");
    }
}

/**
 * @brief HW504硬件初始化
 */
void HW504_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    ADC_ChannelConfTypeDef sConfig = {0};
    
    HW504_GPIO_CLK_ENABLE();
    HW504_ADC3_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();
    
    // 配置模拟输入引脚（摇杆X/Y）
    GPIO_InitStruct.Pin = HW504_LEFT_VRX_GPIO_PIN | HW504_LEFT_VRY_GPIO_PIN | 
                         HW504_RIGHT_VRX_GPIO_PIN | HW504_RIGHT_VRY_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(HW504_GPIO_PORT, &GPIO_InitStruct);
    
    // 配置按键引脚
    GPIO_InitStruct.Pin = HW504_LEFT_SW_GPIO_PIN | HW504_RIGHT_SW_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(HW504_GPIO_PORT, &GPIO_InitStruct);
    
    // 初始化定时器2
    HW504_Init_Timer2();
    
    // 配置DMA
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
        printf("DMA init error\n");
    }
    
    __HAL_LINKDMA(&hadc3, DMA_Handle, hdma_adc3);
    
    // 配置ADC
    hadc3.Instance = HW504_ADC_INT;
    hadc3.Init.ClockPrescaler = ADC_CLOCKPRESCALER_PCLK_DIV4;
    hadc3.Init.Resolution = ADC_RESOLUTION_12B;
    hadc3.Init.ScanConvMode = ENABLE;
    hadc3.Init.ContinuousConvMode = DISABLE;
    hadc3.Init.DiscontinuousConvMode = DISABLE;
    hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
    hadc3.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO;
    hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc3.Init.NbrOfConversion = HW504_CH_NUM;
    hadc3.Init.DMAContinuousRequests = ENABLE;
    hadc3.Init.EOCSelection = ADC_EOC_SEQ_CONV;
    
    if (HAL_ADC_Init(&hadc3) != HAL_OK)
    {
        printf("ADC init error\n");
    }
    
    // 配置ADC通道 - 左摇杆X
    sConfig.Channel = HW504_LEFT_VRX_ADC_CHANNEL;
    sConfig.Rank = HW504_LEFT_VRX_RANK;
    sConfig.SamplingTime = HW504_ADC_SAMPLETIME;
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("ADC channel left X error\n");
    }
    
    // 配置ADC通道 - 左摇杆Y
    sConfig.Channel = HW504_LEFT_VRY_ADC_CHANNEL;
    sConfig.Rank = HW504_LEFT_VRY_RANK;
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("ADC channel left Y error\n");
    }
    
    // 配置ADC通道 - 右摇杆X
    sConfig.Channel = HW504_RIGHT_VRX_ADC_CHANNEL;
    sConfig.Rank = HW504_RIGHT_VRX_RANK;
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("ADC channel right X error\n");
    }
    
    // 配置ADC通道 - 右摇杆Y
    sConfig.Channel = HW504_RIGHT_VRY_ADC_CHANNEL;
    sConfig.Rank = HW504_RIGHT_VRY_RANK;
    if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
    {
        printf("ADC channel right Y error\n");
    }
    
    // 初始状态为休眠
    dual_joystick.current_mode = JOYSTICK_SLEEP;
    HW504_EnableADC(0);
}

/**
 * @brief 处理摇杆数据并生成遥控指令
 */
void HW504_ProcessData(void)
{
    uint32_t current_time = HAL_GetTick();
    
    // 处理左摇杆数据 (横滚/俯仰)
    dual_joystick.left.x = (int16_t)adc_data[0] - JOYSTICK_MIDDLE;
    dual_joystick.left.y = (int16_t)adc_data[1] - JOYSTICK_MIDDLE;
    if(abs(dual_joystick.left.x) < DEAD_ZONE) dual_joystick.left.x = 0;
    if(abs(dual_joystick.left.y) < DEAD_ZONE) dual_joystick.left.y = 0;
    
    // 处理右摇杆数据 (偏航/油门)
    dual_joystick.right.x = (int16_t)adc_data[2] - JOYSTICK_MIDDLE;
    dual_joystick.right.y = (int16_t)adc_data[3] - JOYSTICK_MIDDLE;
    if(abs(dual_joystick.right.x) < DEAD_ZONE) dual_joystick.right.x = 0;
    if(abs(dual_joystick.right.y) < DEAD_ZONE) dual_joystick.right.y = 0;
    
    // 读取按键状态
    dual_joystick.left.button = (HAL_GPIO_ReadPin(HW504_GPIO_PORT, HW504_LEFT_SW_GPIO_PIN) == GPIO_PIN_RESET);
    dual_joystick.right.button = (HAL_GPIO_ReadPin(HW504_GPIO_PORT, HW504_RIGHT_SW_GPIO_PIN) == GPIO_PIN_RESET);
    
    // 检测活动状态
    uint16_t left_activity = abs(dual_joystick.left.x) + abs(dual_joystick.left.y);
    uint16_t right_activity = abs(dual_joystick.right.x) + abs(dual_joystick.right.y);
    
    dual_joystick.left.is_active = (left_activity > ACTIVITY_THRESHOLD) || dual_joystick.left.button;
    dual_joystick.right.is_active = (right_activity > ACTIVITY_THRESHOLD) || dual_joystick.right.button;
    
    // 更新活动时间
    if(dual_joystick.left.is_active || dual_joystick.right.is_active)
    {
        dual_joystick.left.last_activity = current_time;
        dual_joystick.right.last_activity = current_time;
    }
    
    // 生成遥控指令 (映射到对应范围)
    remote_cmd.roll = (float)dual_joystick.left.x / JOYSTICK_MIDDLE;         // -1.0 ~ 1.0
    remote_cmd.pitch = (float)dual_joystick.left.y / JOYSTICK_MIDDLE;        // -1.0 ~ 1.0
    remote_cmd.yaw = (float)dual_joystick.right.x / JOYSTICK_MIDDLE;         // -1.0 ~ 1.0
    remote_cmd.throttle = (float)(dual_joystick.right.y + JOYSTICK_MIDDLE) / ADC_MAX_VALUE;  // 0.0 ~ 1.0
    
    // 限制油门最小值为0
    if(remote_cmd.throttle < 0.0f) remote_cmd.throttle = 0.0f;
    
    // 设置时间戳
    remote_cmd.timestamp = xTaskGetTickCount();
    
    // 发送到队列
    if(remote_cmd_queue != NULL)
    {
        xQueueSend(remote_cmd_queue, &remote_cmd, 0);
    }
}

/**
 * @brief 更新状态机
 */
void HW504_UpdateStateMachine(void)
{
    uint32_t current_time = HAL_GetTick();
    uint32_t left_inactive = current_time - dual_joystick.left.last_activity;
    uint32_t right_inactive = current_time - dual_joystick.right.last_activity;
    uint32_t inactive_time = (left_inactive > right_inactive) ? left_inactive : right_inactive;
    
    switch(dual_joystick.current_mode)
    {
        case JOYSTICK_SLEEP:
            // 任何按键按下唤醒
            if(dual_joystick.left.button || dual_joystick.right.button)
            {
                dual_joystick.current_mode = JOYSTICK_IDLE;
                HW504_EnableADC(1);
                HW504_AdjustSamplingRate(dual_joystick.current_mode);
                printf("Joystick wake up\n");
                dual_joystick.left.last_activity = current_time;
                dual_joystick.right.last_activity = current_time;
            }
            break;
            
        case JOYSTICK_IDLE:
            // 检测活动状态
            if(dual_joystick.left.is_active || dual_joystick.right.is_active)
            {
                dual_joystick.current_mode = JOYSTICK_ACTIVE;
                HW504_AdjustSamplingRate(dual_joystick.current_mode);
                printf("Joystick active\n");
            }
            // 5秒无活动进入休眠
            else if(inactive_time > 5000)
            {
                dual_joystick.current_mode = JOYSTICK_SLEEP;
                HW504_EnableADC(0);
                printf("Joystick sleep\n");
            }
            break;
            
        case JOYSTICK_ACTIVE:
            // 1秒无活动进入空闲
            if(!dual_joystick.left.is_active && !dual_joystick.right.is_active)
            {
                if(inactive_time > 1000)
                {
                    dual_joystick.current_mode = JOYSTICK_IDLE;
                    HW504_AdjustSamplingRate(dual_joystick.current_mode);
                    printf("Joystick idle\n");
                }
            }
            break;
    }
}

/**
 * @brief 使能/禁用ADC转换
 */
void HW504_EnableADC(uint8_t enable)
{
    if(enable)
    {
        HAL_TIM_Base_Start(&htim2);
        HAL_ADC_Start_DMA(&hadc3, (uint32_t*)adc_data, HW504_CH_NUM);
    }
    else
    {
        HAL_ADC_Stop_DMA(&hadc3);
        HAL_TIM_Base_Stop(&htim2);
    }
}

/**
 * @brief 调整采样率
 */
void HW504_AdjustSamplingRate(JoystickMode mode)
{
    uint32_t prescaler, period;
    
    switch(mode)
    {
        case JOYSTICK_SLEEP:
            return;
            
        case JOYSTICK_IDLE:
            // 10Hz采样率
            prescaler = 8400 - 1;
            period = 1000 - 1;
            break;
            
        case JOYSTICK_ACTIVE:
            // 100Hz采样率
            prescaler = 8400 - 1;
            period = 100 - 1;
            break;
            
        default:
            return;
    }
    
    HAL_TIM_Base_Stop(&htim2);
    htim2.Instance->PSC = prescaler;
    htim2.Instance->ARR = period;
    HAL_TIM_Base_Init(&htim2);
    HAL_TIM_Base_Start(&htim2);
}

/**
 * @brief HW504任务
 */
void Task_HW504(void *pvParameters)
{
    char lx_str[24], ly_str[24], rx_str[24], ry_str[24];
    char btn_str[32], mode_str[24];
    
    printf("Initializing HW504 Dual Joysticks...\n");
    HW504_Init();
    lcd_show_string(10, 30, 200, 32, 32, "Dual Joystick Init", RED);
    
    dual_joystick.left.last_activity = HAL_GetTick();
    dual_joystick.right.last_activity = HAL_GetTick();
    
    printf("Joysticks initialized. Current mode: SLEEP\n");
    
    while (1)
    {
        HW504_ProcessData();
        HW504_UpdateStateMachine();
        
        // 显示数据
        sprintf(lx_str, "L-X: %4d", dual_joystick.left.x);
        sprintf(ly_str, "L-Y: %4d", dual_joystick.left.y);
        sprintf(rx_str, "R-X: %4d", dual_joystick.right.x);
        sprintf(ry_str, "R-Y: %4d", dual_joystick.right.y);
        sprintf(btn_str, "BTNs: L:%d R:%d", dual_joystick.left.button, dual_joystick.right.button);
        
        switch(dual_joystick.current_mode)
        {
            case JOYSTICK_SLEEP: sprintf(mode_str, "Mode: SLEEP"); break;
            case JOYSTICK_IDLE: sprintf(mode_str, "Mode: IDLE"); break;
            case JOYSTICK_ACTIVE: sprintf(mode_str, "Mode: ACTIVE"); break;
        }
        
        lcd_show_string(10, 70, 200, 32, 32, lx_str, RED);
        lcd_show_string(10, 110, 200, 32, 32, ly_str, RED);
        lcd_show_string(10, 150, 200, 32, 32, rx_str, RED);
        lcd_show_string(10, 190, 200, 32, 32, ry_str, RED);
        lcd_show_string(10, 230, 240, 32, 32, btn_str, RED);
        lcd_show_string(10, 270, 200, 32, 32, mode_str, RED);
        
        // 打印调试信息
        printf("L:X=%4d,Y=%4d; R:X=%4d,Y=%4d; BTNs:L=%d,R=%d; Mode=%d\n",
               dual_joystick.left.x, dual_joystick.left.y,
               dual_joystick.right.x, dual_joystick.right.y,
               dual_joystick.left.button, dual_joystick.right.button,
               dual_joystick.current_mode);
        
        // 根据模式延时
        switch(dual_joystick.current_mode)
        {
            case JOYSTICK_SLEEP:
                vTaskDelay(1000);
                break;
                
            case JOYSTICK_IDLE:
                vTaskDelay(100);
                break;
                
            case JOYSTICK_ACTIVE:
                vTaskDelay(10);
                break;
        }
    }
}

void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == HW504_ADC_INT)
    {
        // 硬件初始化已在HW504_Init中完成
    }
}

void HAL_DMA_MspInit(DMA_HandleTypeDef* hdma)
{
    if(hdma->Instance == HW504_DMA_INT)
    {
        // 硬件初始化已在HW504_Init中完成
    }
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    UNUSED(hadc);
}