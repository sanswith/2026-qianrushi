#ifndef __W5500_CONF_H
#define __W5500_CONF_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
#include "./ETHERNET/wizchip_conf.h"
#include "./ETHERNET/socket.h"
#include "./ETHERNET/w5500.h"
#include "./BSP/SPI/spi.h"
#include "string.h"

enum W5500_CS_STATE{
    W5500_TX = 1, W5500_RX = 2
};

#define W5500_TX_CS_GPIO_PORT GPIOG
#define W5500_TX_CS_GPIO_PIN GPIO_PIN_13
#define W5500_TX_CS_GPIO_CLK_ENABLE()    \
    do                                \
    {                                 \
        __HAL_RCC_GPIOG_CLK_ENABLE(); \
    } while (0)
#define W5500_TX_CS_HIGH() (GPIOG->BSRR = (uint32_t)(1 << 13))      // 设置 PG13 为高电平
#define W5500_TX_CS_LOW() (GPIOG->BSRR = (uint32_t)(1 << 13) << 16) // 设置 PG13 为低电平

#define W5500_TX_RESET_GPIO_PORT GPIOG
#define W5500_TX_RESET_GPIO_PIN GPIO_PIN_14
#define W5500_TX_RESET_GPIO_CLK_ENABLE() \
    do                                \
    {                                 \
        __HAL_RCC_GPIOG_CLK_ENABLE(); \
    } while (0)
#define W5500_TX_RESET_HIGH() (GPIOG->BSRR = (uint32_t)(1 << 14))       // 设置 PG14 为高电平
#define W5500_TX_RESET_LOW() (GPIOG->BSRR = (uint32_t)(1 << (14 + 16))) // 设置 PG14 为低电平

#define W5500_RX_CS_GPIO_PORT GPIOH
#define W5500_RX_CS_GPIO_PIN GPIO_PIN_14
#define W5500_RX_CS_GPIO_CLK_ENABLE()    \
    do                                \
    {                                 \
        __HAL_RCC_GPIOH_CLK_ENABLE(); \
    } while (0)
#define W5500_RX_CS_HIGH() (GPIOH->BSRR = (uint32_t)(1 << 14))      // 设置 PH14 为高电平
#define W5500_RX_CS_LOW() (GPIOH->BSRR = (uint32_t)(1 << 14) << 16) // 设置 PH14 为低电平

#define W5500_RX_RESET_GPIO_PORT GPIOH
#define W5500_RX_RESET_GPIO_PIN GPIO_PIN_15
#define W5500_RX_RESET_GPIO_CLK_ENABLE() \
    do                                \
    {                                 \
        __HAL_RCC_GPIOH_CLK_ENABLE(); \
    } while (0)
#define W5500_RX_RESET_HIGH() (GPIOH->BSRR = (uint32_t)(1 << 15))       // 设置 PH15 为高电平
#define W5500_RX_RESET_LOW() (GPIOH->BSRR = (uint32_t)(1U << (15 + 16))) // 设置 PH15 为低电平



void W5500_Init(void);
void Register_W5500_TX_CS(void);
void Register_W5500_RX_CS(void);
void Register_W5500_SPI(void);
void W5500_ConfigNet(void);
void W5500_SetTimeout(uint8_t cnt, uint16_t time);
void W5500_Socket_TCP(uint8_t sn);
void W5500_TX_Socket_TCP(uint8_t sn);
void W5500_RX_Socket_TCP(uint8_t sn);
void W5500_Socket_UDP(uint8_t sn);
void W5500_TCP_Connect(uint8_t sn);
void W5500_TX_TCP_Connect(uint8_t sn);
void W5500_RX_TCP_Connect(uint8_t sn);
uint8_t W5500_TX_State(uint8_t sn);
uint8_t W5500_RX_State(uint8_t sn);
void W5500_TX_Link(uint8_t sn);
void W5500_RX_Link(uint8_t sn);
int32_t TCP_Send_Byte_Len(uint8_t sn, uint8_t *buf, uint16_t len);
int32_t TCP_Receive_Byte_Len(uint8_t sn, uint8_t *buf, uint16_t len);
		
#endif
