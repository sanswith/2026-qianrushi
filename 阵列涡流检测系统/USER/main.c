#include "include.h"
#include <stdlib.h>

#define RX_BUFFER_SIZE 8


int sn = 1;

extern volatile int circle_count;
extern int flagEncoder;
extern volatile int EncoderDirection;

/* 注意不同模式修改 */
/* TCP_STATE or USART_STATE */
enum Transform_State transform_state = TCP_STATE;
/* Butterworth or Bessel */
enum Fliter_Type myFliter = Butterworth;

int len = 0;
int thelen = 0;		
int ppr = 1000 * 2; 
int C = 30;			

void TCP_Transform(void);
void USART_Transform(void);

int main(void)
{
	NVIC_SetPriorityGrouping(NVIC_PriorityGroup_2);

	SystemInit();	   
	uart_init(115200); 
	delay_init(168);   

	Init_AD9959();	   
	AD7616_Init();	   
	CD74HC4067_Init(); 

	Encoder_Init();				
	TIM3_Int_Init(1, 8400 - 1); 
	/* PWM波频率为 168MHz / (33+1) / (1+1) =  2.47MHz*/
	TIM1_PWM_Init(33, 1);

	if (transform_state == TCP_STATE)
	{
		W5500_Init();
		W5500_Socket_TCP(sn);
	}

	//	printf("System Init Finished. Encoder Mode Ready.\r\n");

	while (1)
	{
		Instruction_Receiving_Usart(&transform_state);

		switch (transform_state)
		{
		case TCP_STATE:
			TCP_Transform();
			break;

		case USART_STATE:
			USART_Transform();
			break;
		}
	}
}

void TCP_Transform(void)
{
	switch (getSn_SR(sn))
	{
	case SOCK_CLOSED:
		W5500_Socket_TCP(sn);
		break;
	case SOCK_INIT:
		W5500_TCP_Connect(sn);
		break;
	case SOCK_ESTABLISHED:
		Instruction_Receiving_TCP(sn);

		if (ClearFlag == 1)
		{
			ClearFlag = 0;
			Calibrate();
		}
		
		/* 触发编码器中断 */
//		if (flagEncoder == 1)
//		{
//			flagEncoder = 0;				/* 清除编码器中断标志位 */
//			thelen = EncoderDirection; 
//		}
		Data_Acquisition(1);
		Feature_Extraction();
		Mode_Selection_TCP(EigenvalueFlag);
		break;
	default:
		break;
	}
}

void USART_Transform(void)
{
	if (ClearFlag == 1)
	{
		ClearFlag = 0;
		Calibrate();
	}

//	if (flagEncoder == 1)
//	{
//		flagEncoder = 0;					  
//		thelen = EncoderDirection;			  
		Data_Acquisition(1);				  
		Feature_Extraction();				  
		Mode_Selection_USART(EigenvalueFlag);
//	} 
}
