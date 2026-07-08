#include "include.h"

int16_t adc_data_a[8];
int16_t adc_data_b[8];
float s_volt_a[8];
float s_volt_b[8];
u8 AD7616_CH_NUM = 1;

void AD7616_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHB1PeriphClockCmd(AD7616_RESET_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_MOSI_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_SDOB_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_SDOA_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_SCK_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_CS_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_BUSY_GPIO_CLK, ENABLE);
    RCC_AHB1PeriphClockCmd(AD7616_CONVST_GPIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;      /* 输出 */
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;     /* 推挽 */
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;       /* 上拉 */
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz; /* 高速 */

    GPIO_InitStruct.GPIO_Pin = AD7616_RESET_GPIO_PIN;
    GPIO_Init(AD7616_RESET_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AD7616_MOSI_GPIO_PIN;
    GPIO_Init(AD7616_MOSI_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AD7616_SCK_GPIO_PIN;
    GPIO_Init(AD7616_SCK_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AD7616_CS_GPIO_PIN;
    GPIO_Init(AD7616_CS_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AD7616_CONVST_GPIO_PIN;
    GPIO_Init(AD7616_CONVST_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN; /* 输入 */

    /* 数据输入引脚配置 */
    GPIO_InitStruct.GPIO_Pin = AD7616_SDOB_GPIO_PIN;
    GPIO_Init(AD7616_SDOB_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AD7616_SDOA_GPIO_PIN;
    GPIO_Init(AD7616_SDOA_GPIO_PORT, &GPIO_InitStruct);

    /* BUSY引脚配置 */
    GPIO_InitStruct.GPIO_Pin = AD7616_BUSY_GPIO_PIN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL; /* 浮空 */
    GPIO_Init(AD7616_BUSY_GPIO_PORT, &GPIO_InitStruct);

    AD7616_State_Init();

    delay_ms(1);
    AD7616_Reset();
    delay_ms(10);

    AD7616_Write_Data(0x8400 | OVER_SAMPLE_128);  /* 配置寄存器复位，8倍过采样 */
    AD7616_Write_Data(0x8600);                    /* 通道寄存器复位 */
    AD7616_Write_Data(0x8800 | AD7616_Range_2V5); /* ±2.5V输入 */
    AD7616_Write_Data(0x8A00 | AD7616_Range_2V5); /* ±2.5V输入 */
    AD7616_Write_Data(0x8C00 | AD7616_Range_2V5); /* ±2.5V输入 */
    AD7616_Write_Data(0x8E00 | AD7616_Range_2V5); /* ±2.5V输入 */
}

/**
 * @brief 引脚配置初始化
 */
void AD7616_State_Init(void)
{

    AD7616_SCK = 1;
    AD7616_CS = 1;

    AD7616_CONVST = 0;
}

/**
 * @brief AD7616完全复位
 */
void AD7616_Reset(void)
{
    AD7616_RESET = 1;
    delay_us(1);
    AD7616_RESET = 0;
    delay_us(2);
    AD7616_RESET = 1;
}

/**
 * @brief 启动转换
 */
void AD7616_Start_Convst(void)
{
    AD7616_CONVST = 1;
    AD7616_CONVST = 1;
    delay_us(1);
    AD7616_CONVST = 0;
    AD7616_CONVST = 0;
    delay_us(1);
}

/**
 * @brief 读取一个通道的数据
 *
 * @param CHA_Data 通道A的数据
 * @param CHB_Data 通道B的数据
 */
void AD7616_SPI_Read(int16_t *CHA_Data, int16_t *CHB_Data)
{
    uint16_t rxdata_a = 0;
    uint16_t rxdata_b = 0;

    AD7616_CS = 0;

    for (int i = 0; i < 16; i++)
    {
        rxdata_a <<= 1;
        rxdata_b <<= 1;

        AD7616_SCK = 0;

        if (AD7616_SDOA == SET)
        {
            rxdata_a++;
        }
        if (AD7616_SDOB == SET)
        {
            rxdata_b++;
        }

        AD7616_SCK = 1;
    }

    AD7616_CS = 1;
    *CHA_Data = rxdata_a;
    *CHB_Data = rxdata_b;
}

/**
 * @brief 读取通道数据
 * @param ch: 采样的AD7616通道 为 0 ~ 7
 */
void AD7616_Read_Data(uint8_t ch)
{
    if (ch > 7)
    {
        ch = 0;
    }
    AD7616_Write_Data(0x8600 | ((ch & 0x07) << 4) | (ch & 0x07));
    AD7616_Start_Convst();

    while (AD7616_BUSY == 1)
    {
        delay_us(1);
    }

    AD7616_SPI_Read(&adc_data_a[0], &adc_data_b[0]);
}


/**
 * @brief 输入范围为5V的转换
 */
void AD7616_Mask(void)
{
    s_volt_a[0] = (float)((adc_data_a[0] * 2500.0) / 32768);
    s_volt_b[0] = (float)((adc_data_b[0] * 2500.0) / 32768);
}

/**
 * @brief 向寄存器写入数据
 *
 * @param txdata 写入格式：最高位为1，而后6位地址，最后9位数据
 */
void AD7616_Write_Data(uint16_t txdata)
{
    AD7616_CS = 0;

    for (int i = 0; i < 16; i++)
    {
        if (txdata & 0x8000)
        {
            AD7616_MOSI = 1;
        }
        else
        {
            AD7616_MOSI = 0;
        }
        AD7616_SCK = 0;
        txdata <<= 1;
        AD7616_SCK = 1;
    }

    AD7616_CS = 1;

    AD7616_MOSI = 0;
}
