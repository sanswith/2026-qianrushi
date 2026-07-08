#include "encoder.h"
#include "include.h" // 包含 delay.h, sys.h 等

volatile int circle_count = 0;
int flagEncoder = 0;

/* 1: 正转, 0: 反转 */
volatile int EncoderDirection = 1; 

/*
 * 初始化编码器引脚和外部中断
 * A相: PD3 (使用中断)
 * B相: PD4 (普通输入读取)
 */
void Encoder_Init(void)
{
    GPIO_InitTypeDef   GPIO_InitStructure;
    NVIC_InitTypeDef   NVIC_InitStructure;
    EXTI_InitTypeDef   EXTI_InitStructure;

    // 1. 开启时钟：GPIOD 和 SYSCFG
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // 2. 配置 GPIO PD3 和 PD4 为输入模式
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; // 上拉
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // 3. 映射 PD3 到 EXTI Line 3
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOD, EXTI_PinSource3);

    // 4. 配置 EXTI Line 3 (双边沿触发，提高分辨率)
    EXTI_InitStructure.EXTI_Line = EXTI_Line3;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // 5. 配置 NVIC
    NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1; 
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 初始化变量
    circle_count = 0;
    flagEncoder = 0;
		EncoderDirection = 1;
}

int64_t Encoder_Get(void)
{
    return circle_count;
}

/* 外部中断服务函数 - PD3 */
void EXTI3_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line3) != RESET)
    {
        // 置位标志，通知主循环进行涡流采集
        flagEncoder = 1; 

        uint8_t A_State = GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_3);
        uint8_t B_State = GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_4);

        // 简单的正交解码逻辑
        if(A_State == 1) // A相 上升沿
        {
            if(B_State == 0)
						{							
							circle_count++; // 正转
						  EncoderDirection = 1; // 记录方向：正转
						}
            else 
						{
							circle_count--; // 反转
					  	EncoderDirection = 0; // 记录方向：反转
						}
        }
       else // A相 下降沿
        {
            if(B_State == 0) 
            {
                circle_count--; // 反转
                EncoderDirection = 0; // 记录方向：反转
            }
            else 
            {
                circle_count++; // 正转
                EncoderDirection = 1; // 记录方向：正转
            }
        }

        EXTI_ClearITPendingBit(EXTI_Line3);
    }
}
