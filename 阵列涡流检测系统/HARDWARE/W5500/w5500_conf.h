#ifndef __W5500_CONF_H
#define __W5500_CONF_H

#include "include.h"

/*
  PA5   SPI1_SCK
  PA6   SPI1_MISO
  PA7   SPI1_MOSI
  PA15  W5500_CS
*/

#define W5500_CS_GPIO_PORT GPIOA
#define W5500_CS_GPIO_PIN GPIO_Pin_15
#define W5500_CS_GPIO_CLK RCC_AHB1Periph_GPIOA
#define W5500_CS PAout(15)

#define W5500_RESET_GPIO_PORT GPIOD
#define W5500_RESET_GPIO_PIN GPIO_Pin_0
#define W5500_RESET_GPIO_CLK RCC_AHB1Periph_GPIOD
#define W5500_RESET PDout(0)

void W5500_Init(void);
void Register_W5500(void);
void W5500_ConfigNet(void);
void W5500_SetTimeout(u8 cnt, u16 time);
void W5500_Socket_TCP(u8 sn);
void W5500_Socket_UDP(u8 sn);
void W5500_TCP_Connect(u8 sn);
int32_t TCP_Send_Byte_Len(u8 sn, u8 *buf, u16 len);
int32_t TCP_Receive_Byte_Len(u8 sn, u8 *buf, u16 len);

#endif
