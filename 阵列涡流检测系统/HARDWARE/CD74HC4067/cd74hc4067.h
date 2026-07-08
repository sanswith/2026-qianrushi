#ifndef __CD74HC4067_H
#define __CD74HC4067_H

#define CD74HC4067_EN PGout(11)
#define CD74HC4067_EN_GPIO_PORT GPIOG
#define CD74HC4067_EN_GPIO_PORT_PIN GPIO_Pin_11
#define CD74HC4067_EN_GPIO_CLK RCC_AHB1Periph_GPIOG

#define CD74HC4067_S0 PGout(9)
#define CD74HC4067_S0_GPIO_PORT GPIOG
#define CD74HC4067_S0_GPIO_PORT_PIN GPIO_Pin_9
#define CD74HC4067_S0_GPIO_CLK RCC_AHB1Periph_GPIOG

#define CD74HC4067_S1 PGout(10)
#define CD74HC4067_S1_GPIO_PORT GPIOG
#define CD74HC4067_S1_GPIO_PORT_PIN GPIO_Pin_10
#define CD74HC4067_S1_GPIO_CLK RCC_AHB1Periph_GPIOG

#define CD74HC4067_S2 PGout(12)
#define CD74HC4067_S2_GPIO_PORT GPIOG
#define CD74HC4067_S2_GPIO_PORT_PIN GPIO_Pin_12
#define CD74HC4067_S2_GPIO_CLK RCC_AHB1Periph_GPIOG

#define CD74HC4067_S3 PGout(13)
#define CD74HC4067_S3_GPIO_PORT GPIOG
#define CD74HC4067_S3_GPIO_PORT_PIN GPIO_Pin_13
#define CD74HC4067_S3_GPIO_CLK RCC_AHB1Periph_GPIOG

#define CD74HC4067_ENABLE() \
    do                      \
    {                       \
        CD74HC4067_EN = 0;  \
    } while (0)

#define CD74HC4067_DISABLE() \
    do                       \
    {                        \
        CD74HC4067_EN = 1;   \
    } while (0)

void CD74HC4067_Init(void);
void Select_Channel(uint16_t select_channel);

#endif
