#include "include.h"

void CD74HC4067_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHB1PeriphClockCmd(CD74HC4067_EN_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(CD74HC4067_S0_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(CD74HC4067_S1_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(CD74HC4067_S2_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(CD74HC4067_S3_GPIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;

    GPIO_InitStruct.GPIO_Pin = CD74HC4067_EN_GPIO_PORT_PIN;
    GPIO_Init(CD74HC4067_EN_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = CD74HC4067_S0_GPIO_PORT_PIN;
    GPIO_Init(CD74HC4067_S0_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = CD74HC4067_S1_GPIO_PORT_PIN;
    GPIO_Init(CD74HC4067_S1_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = CD74HC4067_S2_GPIO_PORT_PIN;
    GPIO_Init(CD74HC4067_S2_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = CD74HC4067_S3_GPIO_PORT_PIN;
    GPIO_Init(CD74HC4067_S3_GPIO_PORT, &GPIO_InitStruct);

    CD74HC4067_ENABLE();
}


void Select_Channel(uint16_t select_channel) 
{
    CD74HC4067_ENABLE();

    CD74HC4067_S0 = (select_channel >> 0) & 0x1;
    CD74HC4067_S1 = (select_channel >> 1) & 0x1;
    CD74HC4067_S2 = (select_channel >> 2) & 0x1;
    CD74HC4067_S3 = (select_channel >> 3) & 0x1;
}
