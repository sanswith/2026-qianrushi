#ifndef __SPI_H
#define __SPI_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"


/* SPI定义 */
#define SPI1_SPI                    SPI1
#define SPI1_SPI_CLK_ENABLE()       do { __HAL_RCC_SPI1_CLK_ENABLE(); } while (0)
#define SPI1_SCK_GPIO_PORT          GPIOA
#define SPI1_SCK_GPIO_PIN           GPIO_PIN_5
#define SPI1_SCK_GPIO_AF            GPIO_AF5_SPI1
#define SPI1_SCK_GPIO_CLK_ENABLE()  do { __HAL_RCC_GPIOA_CLK_ENABLE(); } while (0)
#define SPI1_MISO_GPIO_PORT         GPIOA
#define SPI1_MISO_GPIO_PIN          GPIO_PIN_6
#define SPI1_MISO_GPIO_AF            GPIO_AF5_SPI1
#define SPI1_MISO_GPIO_CLK_ENABLE() do { __HAL_RCC_GPIOA_CLK_ENABLE(); } while (0)
#define SPI1_MOSI_GPIO_PORT         GPIOA
#define SPI1_MOSI_GPIO_PIN          GPIO_PIN_7
#define SPI1_MOSI_GPIO_AF           GPIO_AF5_SPI1
#define SPI1_MOSI_GPIO_CLK_ENABLE() do { __HAL_RCC_GPIOA_CLK_ENABLE(); } while (0)

/* 函数声明 */
void SPI1_Init(void);                           /* 初始化SPI1 */
void SPI1_SetSpeed(uint32_t speed);            /* 设置SPI1通信波特率 */
uint8_t SPI1_ReadWriteByte(uint8_t txdata);   /* SPI1读写一字节数据 */
uint8_t SPI1_ReadByte(void);
void SPI1_WriteByte(uint8_t TxData);
void SPI1_ReadBurst(uint8_t *pBuffer, uint16_t len);
void SPI1_WriteBurst(uint8_t* pBuffer, uint16_t len);

#endif
