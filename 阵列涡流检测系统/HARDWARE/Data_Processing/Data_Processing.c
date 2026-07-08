#include "include.h"

// 显式定义 RX_BUFFER_SIZE，确保编译器能找到它
#ifndef RX_BUFFER_SIZE
#define RX_BUFFER_SIZE 8
#endif

void AD9959_Fre_Config(uint32_t Fre);
void Frequency_Modify(void);

extern float s_volt_a[8];
extern float s_volt_b[8];
extern enum Fliter_Type myFliter;

char ClearFlag = 0;		 // 校零标志位
char EigenvalueFlag = 0; // 上传特征值选择标志位

// 分时激励，同时采集
// 幅值
float VmagC_R[32] = {0}; // 较零值
float VmagS_R[32] = {0}; // 总值
float VmagA_R[32] = {0}; // 平均值
float Vmag_R[32] = {0};	 // 实际信号值
// 相位
float VmagC_I[32] = {0}; // 较零值
float VmagS_I[32] = {0}; // 总值
float VmagA_I[32] = {0}; // 平均值
float Vmag_I[32] = {0};	 // 实际信号值

void Calibrate(void)
{
	Data_Acquisition(20); // 通道数据采集

	for (int i = 0; i < CHANNEL_NUMS; i++)
	{
		VmagC_R[i] = VmagA_R[i];
		VmagC_I[i] = VmagA_I[i];
	}
}

void Data_Acquisition(int16_t time)
{
	char i = 0;
	char ch = 2;
	if (myFliter == Butterworth)
	{
		ch = 2;
	}
	else if (myFliter == Bessel)
	{
		ch = 0;
	}

	for (i = 0; i < CHANNEL_NUMS; i++)
	{
		VmagS_R[i] = 0;
		VmagS_I[i] = 0;
	}

	for (i = 0; i < time; i++)
	{
		for (int j = 0; j < CHANNEL_NUMS; j++)
		{
			Select_Channel(j); // 切换模拟开关

			AD7616_Read_Data(ch); // 采集
			AD7616_Mask();		 // 转换电压

			VmagS_R[j] = VmagS_R[j] + s_volt_a[0];
			VmagS_I[j] = VmagS_I[j] + s_volt_b[0];

			delay_us(15);
		}
	}

	for (i = 0; i < CHANNEL_NUMS; i++)
	{
		VmagA_R[i] = VmagS_R[i] / time;
		VmagA_I[i] = VmagS_I[i] / time;
	}
}

void Feature_Extraction(void)
{
	for (int i = 0; i < CHANNEL_NUMS; i++)
	{
		Vmag_R[i] = VmagA_R[i] - VmagC_R[i];
		Vmag_I[i] = VmagA_I[i] - VmagC_I[i];
		// Vmag[i] = Vmag[i] < 0 ? -Vmag[i] : Vmag[i];
	}
}

/* 接收上位机指令 */
void Instruction_Receiving_TCP(uint8_t sn)
{
	uint8_t ir;
	uint8_t rxBuff[RX_BUFFER_SIZE];

	ir = getSn_IR(sn);

	if (ir & Sn_IR_RECV)
	{
		setSn_IR(1, Sn_IR_RECV);
		while ((recv(sn, rxBuff, RX_BUFFER_SIZE)) > 0)
		{
			switch (rxBuff[0])
			{
			case 0:
				ClearFlag = 1;
				break;
			case 1:
				EigenvalueFlag = 1;
				break;
			case 2:
				EigenvalueFlag = 2;
				break;
			case 3:
				EigenvalueFlag = 3;
				break;
			case 4:
				EigenvalueFlag = 4;
				break;
			default:
				break;
			}
		}
	}
}

void Instruction_Receiving_Usart(enum Transform_State *state)
{
	if (USART_RX_STA & 0x8000)
	{
		USART_RX_STA = 0;
		*state = USART_STATE;
		switch (USART_RX_BUF[0])
		{
		case 0:
			ClearFlag = 1;
			break;
		case 1:
			EigenvalueFlag = 1;
			break;
		case 2:
			EigenvalueFlag = 2;
			break;
		case 3:
			EigenvalueFlag = 3;
			break;
		case 4:
			EigenvalueFlag = 4;
			break;
		case 0x0f:
			*state = TCP_STATE;
			printf("切换成网口模式 \r\n");
			break;
		case 0xff:
			Frequency_Modify();
			break;
		default:
			break;
		}
	}
}

void Frequency_Modify(void)
{
	uint32_t Fre = 0;

	for (int i = 1; i < 5; i++)
	{
		uint8_t tens = (USART_RX_BUF[i] >> 4) & 0x0F;
		uint8_t units = USART_RX_BUF[i] & 0x0F;

		if (tens > 9 || units > 9)
		{
			Fre = 0;
			break;
		}
		Fre = Fre * 100 + (tens * 10 + units);
	}

	if (Fre != 0)
	{
		AD9959_Fre_Config(Fre);
	}
	else
	{
		AD9959_Fre_Config(1e6);
	}
}

void AD9959_Fre_Config(uint32_t Fre)
{
	AD9959_Set_Fre(AD9959_CH0, Fre);
	AD9959_Set_Fre(AD9959_CH1, Fre);
	AD9959_Set_Fre(AD9959_CH2, Fre);
	AD9959_Set_Fre(AD9959_CH3, Fre);
	IO_Update();
}
