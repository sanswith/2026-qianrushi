#ifndef __AD7616_H
#define __AD7616_H

#include "include.h"

#define OVER_SAMPLE_1 0x0000
#define OVER_SAMPLE_2 0x0004
#define OVER_SAMPLE_4 0x0008
#define OVER_SAMPLE_8 0x000C
#define OVER_SAMPLE_16 0x0010
#define OVER_SAMPLE_32 0x0014
#define OVER_SAMPLE_64 0x0018
#define OVER_SAMPLE_128 0x001C



#define AD7616_Range_10V 0x0000
#define AD7616_Range_5V 0x00AA
#define AD7616_Range_2V5 0x0055

/* 复位引脚 */
#define AD7616_RESET PFout(12)
#define AD7616_RESET_GPIO_PORT GPIOF
#define AD7616_RESET_GPIO_PIN GPIO_Pin_12
#define AD7616_RESET_GPIO_CLK RCC_AHB1Periph_GPIOF

/* 串行模式，为SPI的输出接口 */
#define AD7616_MOSI PEout(14)
#define AD7616_MOSI_GPIO_PORT GPIOE
#define AD7616_MOSI_GPIO_PIN GPIO_Pin_14
#define AD7616_MOSI_GPIO_CLK RCC_AHB1Periph_GPIOE

/* D11/SDOB，串行输出数据 B */
#define AD7616_SDOB PEin(13)
#define AD7616_SDOB_GPIO_PORT GPIOE
#define AD7616_SDOB_GPIO_PIN GPIO_Pin_13
#define AD7616_SDOB_GPIO_CLK RCC_AHB1Periph_GPIOE

/* D12/SDOA，串行输出数据 A */
#define AD7616_SDOA PEin(12)
#define AD7616_SDOA_GPIO_PORT GPIOE
#define AD7616_SDOA_GPIO_PIN GPIO_Pin_12
#define AD7616_SDOA_GPIO_CLK RCC_AHB1Periph_GPIOE

/* 时钟线 */
#define AD7616_SCK PDout(12)
#define AD7616_SCK_GPIO_PORT GPIOD
#define AD7616_SCK_GPIO_PIN GPIO_Pin_12
#define AD7616_SCK_GPIO_CLK RCC_AHB1Periph_GPIOD

/* 片选，低电平有效 */
#define AD7616_CS PDout(11)
#define AD7616_CS_GPIO_PORT GPIOD
#define AD7616_CS_GPIO_PIN GPIO_Pin_11
#define AD7616_CS_GPIO_CLK RCC_AHB1Periph_GPIOD

/* 数据必须在BUSY为高电平时进行读取 */
#define AD7616_BUSY PFin(6)
#define AD7616_BUSY_GPIO_PORT GPIOF
#define AD7616_BUSY_GPIO_PIN GPIO_Pin_6
#define AD7616_BUSY_GPIO_CLK RCC_AHB1Periph_GPIOF

/* CONVST从低电平到高电平时开始转换(会进行一对通道的转换) */
#define AD7616_CONVST PFout(7)
#define AD7616_CONVST_GPIO_PORT GPIOF
#define AD7616_CONVST_GPIO_PIN GPIO_Pin_7
#define AD7616_CONVST_GPIO_CLK RCC_AHB1Periph_GPIOF

void AD7616_Init(void);
void AD7616_State_Init(void);
void AD7616_Reset(void);
void AD7616_Start_Convst(void);
void AD7616_SPI_Read(int16_t *CHA_Data, int16_t *CHB_Data);
void AD7616_Read_Data(uint8_t ch);
void AD7616_Write_Data(uint16_t txdata);
void AD7616_Mask(void);

#endif
