#include "timer.h"
#include "include.h"

// 通用定时器3中断初始化
void TIM3_Int_Init(u16 arr,u16 psc)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE); 
	
	TIM_TimeBaseInitStructure.TIM_Period = arr; 	
	TIM_TimeBaseInitStructure.TIM_Prescaler = psc;  
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure); 
	
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); 
	TIM_Cmd(TIM3, ENABLE); 
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn; 
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01; 
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x03; 
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

void TIM3_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM3, TIM_IT_Update) == SET)
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
	}
}

void TIM1_PWM_Init(uint32_t arr, uint32_t psc)
{
    uint32_t ccr1 = (arr + 1) / 2;

    GPIO_InitTypeDef        GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef       TIM_OCInitStructure;

    /* 开时钟 */
    RCC_AHB1PeriphClockCmd(TIM1_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    /* 复用功能 */
    GPIO_PinAFConfig(TIM1_GPIO_PORT, TIM1_GPIO_AF_PIN, TIM1_GPIO_AF);

    /* 配置PE9为AF推挽 */
    GPIO_InitStructure.GPIO_Pin   = TIM1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(TIM1_GPIO_PORT, &GPIO_InitStructure);

    /* 先用库函数初始化结构体为安全默认 */
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_OCStructInit(&TIM_OCInitStructure);

    /* 基本时基：计数频率 = TIM1CLK / (PSC+1)，周期 = (ARR+1)个计数 */
    TIM_TimeBaseStructure.TIM_Prescaler         = psc;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period            = arr;
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;   /* ★ 高级定时器务必设为0 */
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

    /* CH1 PWM 模式1，高电平有效 */
    TIM_OCInitStructure.TIM_OCMode       = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState  = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity   = TIM_OCPolarity_High;
    TIM_OC1Init(TIM1, &TIM_OCInitStructure);

    /* 预装载 */
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);

    /* 设置占空比：0~ARR */
    TIM_SetCompare1(TIM1, (ccr1 > arr) ? arr : ccr1);

    /* 立即同步一次影子寄存器（可选但推荐） */
    TIM_GenerateEvent(TIM1, TIM_EventSource_Update);

    /* 使能计数器与主输出 */
    TIM_Cmd(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
}

void TIM1_SetDuty(uint32_t ccr1)
{
    /* 运行时动态改占空比（0~ARR） */
    if (ccr1 > TIM1->ARR) ccr1 = TIM1->ARR;
    TIM_SetCompare1(TIM1, ccr1);
}
