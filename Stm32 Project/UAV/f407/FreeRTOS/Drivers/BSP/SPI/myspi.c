#include "./BSP/SPI/myspi.h"
#include "stm32f4xx_hal_spi.h"


void MySPI_W_CE(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState)
{
	HAL_GPIO_WritePin(GPIO_Struct->GPIO_Port, GPIO_Struct->CE_GPIO_Pin, PinState);
}

void MySPI_W_CSN(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState)
{
	HAL_GPIO_WritePin(GPIO_Struct->GPIO_Port, GPIO_Struct->CSN_GPIO_Pin, PinState);
}

//软协议
#ifdef MYSPI_SW

void MySPI_Init(SPI_PinConfigTypeDef *GPIO_Struct)
{
	GPIO_InitTypeDef GPIO_Init_Struct = {0};
	
	GPIO_Init_Struct.Pin = GPIO_Struct->CE_GPIO_Pin | GPIO_Struct->SCK_GPIO_Pin | GPIO_Struct->CSN_GPIO_Pin | GPIO_Struct->MOSI_GPIO_Pin;
	GPIO_Init_Struct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_Init_Struct.Speed = GPIO_SPEED_FREQ_HIGH;
	
	HAL_GPIO_Init(GPIO_Struct->GPIO_Port, &GPIO_Init_Struct);
	
	
	GPIO_Init_Struct.Pin = GPIO_Struct->MISO_GPIO_Pin;
	GPIO_Init_Struct.Mode = GPIO_MODE_INPUT;
	GPIO_Init_Struct.Pull = GPIO_PULLUP;
	
	HAL_GPIO_Init(GPIO_Struct->GPIO_Port, &GPIO_Init_Struct);
	
}


void MySPI_W_SCK(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState)
{
	HAL_GPIO_WritePin(GPIO_Struct->GPIO_Port, GPIO_Struct->SCK_GPIO_Pin, PinState);
}

void MySPI_W_MOSI(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState)
{
	HAL_GPIO_WritePin(GPIO_Struct->GPIO_Port, GPIO_Struct->MOSI_GPIO_Pin, PinState);
}

uint8_t MySPI_R_MISO(SPI_PinConfigTypeDef *GPIO_Struct)
{
	uint8_t data;
	
	data = HAL_GPIO_ReadPin(GPIO_Struct->GPIO_Port, GPIO_Struct->MISO_GPIO_Pin);
	
	return data;
}

uint8_t MySPI_Swap_Byte(SPI_PinConfigTypeDef *GPIO_Struct, uint8_t Byte)
{
	uint8_t i;
	
	for(i = 0; i < 8; i++)
	{
		//移出数据
		if(Byte & 0x80)
		{
			MySPI_W_MOSI(GPIO_Struct, GPIO_PIN_SET);
		}
		else
		{
			MySPI_W_MOSI(GPIO_Struct, GPIO_PIN_RESET);
		}
		
		//左移一位
		Byte <<= 1;
		
		//写完一位，拉高SCK
		MySPI_W_SCK(GPIO_Struct, GPIO_PIN_SET);
		
		//移入数据
		Byte |= MySPI_R_MISO(GPIO_Struct);
		
		//读取一位，拉低SCK
		MySPI_W_SCK(GPIO_Struct, GPIO_PIN_RESET);
		
	}
	
	return Byte;
}

//硬件电路 
#else

//SPI2 句柄
SPI_HandleTypeDef My_SPI2_Handler;

void MySPI_Init(SPI_PinConfigTypeDef *GPIO_Struct)
{
	//初始化SPI电路
	__HAL_RCC_SPI2_CLK_ENABLE();
	
	My_SPI2_Handler.Instance = SPI2;
	My_SPI2_Handler.Init.Mode = SPI_MODE_MASTER;
	My_SPI2_Handler.Init.Direction = SPI_DIRECTION_2LINES;
	My_SPI2_Handler.Init.DataSize = SPI_DATASIZE_8BIT;
	My_SPI2_Handler.Init.CLKPolarity = SPI_POLARITY_LOW;
	My_SPI2_Handler.Init.CLKPhase = SPI_PHASE_1EDGE;
	My_SPI2_Handler.Init.NSS = SPI_NSS_SOFT;
	My_SPI2_Handler.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;//随便定义下，apb1 42Mhz不超过NRF24L01的最大10Mhz即可
	My_SPI2_Handler.Init.FirstBit = SPI_FIRSTBIT_MSB;
	My_SPI2_Handler.Init.TIMode = SPI_TIMODE_DISABLE;
	My_SPI2_Handler.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE; //关闭硬件crc校验。
	My_SPI2_Handler.Init.CRCPolynomial = 0x7; //关闭的情况下默认不生效。
	
	HAL_SPI_Init(&My_SPI2_Handler);
	
	//初始化GPIO
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
	GPIO_InitTypeDef GPIO_Init_Struct = {0};
	
	GPIO_Init_Struct.Pin = GPIO_Struct->CE_GPIO_Pin | GPIO_Struct->CSN_GPIO_Pin;
	GPIO_Init_Struct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_Init_Struct.Speed = GPIO_SPEED_FREQ_HIGH;
	
	HAL_GPIO_Init(GPIO_Struct->GPIO_Port, &GPIO_Init_Struct);
	
	GPIO_Init_Struct.Pin = GPIO_Struct->SCK_GPIO_Pin | GPIO_Struct->MOSI_GPIO_Pin;
	GPIO_Init_Struct.Mode = GPIO_MODE_AF_PP;
	GPIO_Init_Struct.Alternate = GPIO_AF5_SPI2;
	
	HAL_GPIO_Init(GPIO_Struct->GPIO_Port, &GPIO_Init_Struct);
	
	
	GPIO_Init_Struct.Pin = GPIO_Struct->MISO_GPIO_Pin;
	GPIO_Init_Struct.Mode = GPIO_MODE_AF_PP;
	GPIO_Init_Struct.Pull = GPIO_PULLUP;
	
	HAL_GPIO_Init(GPIO_Struct->GPIO_Port, &GPIO_Init_Struct);
	
	//开启spi
	__HAL_SPI_ENABLE(&My_SPI2_Handler);
	
	
}

uint8_t MySPI_Swap_Byte(SPI_PinConfigTypeDef *GPIO_Struct, uint8_t Byte)
{
		uint8_t rxdata;
    HAL_SPI_TransmitReceive(&My_SPI2_Handler, &Byte, &rxdata, 1, 1000);
    return rxdata; /* 返回收到的数据 */
}

#endif




