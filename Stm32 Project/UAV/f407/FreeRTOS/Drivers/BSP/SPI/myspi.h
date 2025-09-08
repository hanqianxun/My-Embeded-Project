#ifndef __MY_SPI_H
#define __MY_SPI_H

#include "stm32f4xx_hal.h"

//#define MYSPI_SW

//默认走同一port
typedef struct {
	  GPIO_TypeDef *GPIO_Port;
    uint16_t CE_GPIO_Pin;
		uint16_t CSN_GPIO_Pin;
		uint16_t SCK_GPIO_Pin;
		uint16_t MISO_GPIO_Pin;
		uint16_t MOSI_GPIO_Pin;
		uint16_t IRQ_GPIO_PIN;
}SPI_PinConfigTypeDef;

void MySPI_Init(SPI_PinConfigTypeDef *GPIO_Struct);
void MySPI_W_CE(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState);
void MySPI_W_CSN(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState);

#ifdef MYSPI_SW
void MySPI_W_SCK(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState);
void MySPI_W_MOSI(SPI_PinConfigTypeDef *GPIO_Struct, GPIO_PinState PinState);
uint8_t MySPI_R_MISO(SPI_PinConfigTypeDef *GPIO_Struct);
#endif

uint8_t MySPI_Swap_Byte(SPI_PinConfigTypeDef *GPIO_Struct, uint8_t Byte);

#endif
