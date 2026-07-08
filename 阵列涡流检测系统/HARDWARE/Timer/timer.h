#ifndef _TIMER_H
#define _TIMER_H
#include "sys.h"

#define TIM1_GPIO PEout(9)
#define TIM1_GPIO_PORT GPIOE
#define TIM1_GPIO_PIN GPIO_Pin_9
#define TIM1_GPIO_AF_PIN GPIO_PinSource9
#define TIM1_GPIO_AF GPIO_AF_TIM1
#define TIM1_GPIO_CLK RCC_AHB1Periph_GPIOE

void TIM1_PWM_Init(uint32_t arr, uint32_t psc);
void TIM1_SetDuty(uint32_t ccr1);
void TIM3_Int_Init(u16 arr,u16 psc);
#endif
