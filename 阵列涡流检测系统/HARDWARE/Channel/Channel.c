#include "include.h"

extern int sn;
extern int thelen;

// 新增：存放长度(1个) + 涡流数据(32个)
int AD7616_ConvertedValue[33]; 
//幅值+相位(32个)
int AD7616_ConvertedValue_b[32];

void Mode_Selection_TCP(char mode)
{
	// TCP部分保持原样，未修改
	uint8_t Tx_Buffer[4 + CHANNEL_NUMS * 2];
	uint8_t Convert_Arr[4 + CHANNEL_NUMS * 2];

	Tx_Buffer[0] = 0xAA;
	Tx_Buffer[1] = 0xBB;

	for (int i = 2; i < 2 + CHANNEL_NUMS * 2; i += 2)
	{
		Vmag_R[i / 2 - 1] *= 10;
		Tx_Buffer[i] = ((short int)(Vmag_R[i / 2 - 1])) >> 8;
		Tx_Buffer[i + 1] = (short int)(Vmag_R[i / 2 - 1]);
	}

	Tx_Buffer[2 + CHANNEL_NUMS * 2] = 0xBB;
	Tx_Buffer[3 + CHANNEL_NUMS * 2] = 0xAA;

	Convert_Arr[0] = 0xAA;
	Convert_Arr[1] = 0xBB;

	for (int i = 2; i < 2 + CHANNEL_NUMS * 2; i += 4)
	{
		Convert_Arr[i] = Tx_Buffer[i+2];
		Convert_Arr[i+1] = Tx_Buffer[i+3];
		Convert_Arr[i+2] = Tx_Buffer[i];
		Convert_Arr[i+3] = Tx_Buffer[i+1];
	}

	Convert_Arr[2 + CHANNEL_NUMS * 2] = 0xBB;
	Convert_Arr[3 + CHANNEL_NUMS * 2] = 0xAA;
	
	switch (mode)
	{
	default:
		send(sn, Convert_Arr, 4 + CHANNEL_NUMS * 2);
		break;
	}
}

void Mode_Selection_USART(char mode)
{
	int i;

	AD7616_ConvertedValue[0] = thelen;

	for(i = 0; i < CHANNEL_NUMS; i++)
	{
		AD7616_ConvertedValue[i + 1] = (int)(Vmag_R[i] * 100);
		AD7616_ConvertedValue[i + 17] = (int)(Vmag_I[i] * 100);
	}

	switch (mode)
	{
		default:
			printf("$%d", AD7616_ConvertedValue[0]); // 打印长度
			
			for(i = 1; i <= CHANNEL_NUMS * 2; i++)
			{
				printf(" %d", AD7616_ConvertedValue[i]); // 打印16个通道数据
			}
			printf(";"); // 结束符
		break;
	}
}
