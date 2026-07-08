#include "./BSP/SPI/spi.h"

/* SPI 和 DMA 句柄 */
SPI_HandleTypeDef g_spi1_handle = {0};
DMA_HandleTypeDef hdma_spi1_tx;
DMA_HandleTypeDef hdma_spi1_rx;

/**
 * @brief   初始化SPI1
 * @param   无
 * @retval  无
 */
void SPI1_Init(void)
{
    /* 配置SPI1 */
    g_spi1_handle.Instance = SPI1_SPI;
    g_spi1_handle.Init.Mode = SPI_MODE_MASTER;                                               /* 工作模式 */
    g_spi1_handle.Init.Direction = SPI_DIRECTION_2LINES;                                     /* 通信模式 */
    g_spi1_handle.Init.DataSize = SPI_DATASIZE_8BIT;                                         /* 数据帧大小 */
    g_spi1_handle.Init.CLKPolarity = SPI_POLARITY_HIGH;                                      /* 时钟极性 */
    g_spi1_handle.Init.CLKPhase = SPI_PHASE_2EDGE;                                           /* 时钟相位 */
    g_spi1_handle.Init.NSS = SPI_NSS_SOFT;                                                   /* 片选信号 */
    g_spi1_handle.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;                        /* 波特率分频系数(后续会被SetSpeed覆盖) */
    g_spi1_handle.Init.FirstBit = SPI_FIRSTBIT_MSB;                                          /* MSB或LSB传输 */
    g_spi1_handle.Init.TIMode = SPI_TIMODE_DISABLE;                                          /* TI模式 */
    g_spi1_handle.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;                          /* CRC校验 */
    g_spi1_handle.Init.CRCPolynomial = 7;                                                    /* CRC多项式 */
    g_spi1_handle.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;                                  /* CRC长度 */
    g_spi1_handle.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;                                     /* NSSP信号 */
    g_spi1_handle.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;                                   /* NSSP极性 */
    g_spi1_handle.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;                            /* FiFo阈值 */
    g_spi1_handle.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN; /* 发送CRC计算初始化模式 */
    g_spi1_handle.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN; /* 接收CRC计算初始化模式 */
    g_spi1_handle.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;                    /* 数据传输前延时 */
    g_spi1_handle.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;      /* 数据传输间延时 */
    g_spi1_handle.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;              /* 自动管理连续传输 */
    g_spi1_handle.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE;                  /* 禁用时保持IO状态 */
    g_spi1_handle.Init.IOSwap = SPI_IO_SWAP_DISABLE;                                         /* 交替MISO和MOSI引脚 */

    HAL_SPI_Init(&g_spi1_handle);

    __HAL_SPI_ENABLE(&g_spi1_handle);

    SPI1_ReadWriteByte(0xFF);
}

/**
 * @brief   HAL库SPI1初始化MSP函数，包含 DMA 配置
 * @param   无
 * @retval  无
 */
void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
    GPIO_InitTypeDef gpio_init_struct = {0};
    RCC_PeriphCLKInitTypeDef rcc_periph_clk_init_struct = {0};

    if (hspi->Instance == SPI1_SPI)
    {
        /* 配置时钟 */
        rcc_periph_clk_init_struct.PeriphClockSelection = RCC_PERIPHCLK_SPI123;
        rcc_periph_clk_init_struct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL;
        HAL_RCCEx_PeriphCLKConfig(&rcc_periph_clk_init_struct);

        /* 时钟使能 */
        SPI1_SPI_CLK_ENABLE();
        SPI1_SCK_GPIO_CLK_ENABLE();
        SPI1_MISO_GPIO_CLK_ENABLE();
        SPI1_MOSI_GPIO_CLK_ENABLE();

        /* 配置引脚 */
        gpio_init_struct.Pin = SPI1_SCK_GPIO_PIN;
        gpio_init_struct.Mode = GPIO_MODE_AF_PP;
        gpio_init_struct.Pull = GPIO_PULLUP;
        gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        gpio_init_struct.Alternate = SPI1_SCK_GPIO_AF;
        HAL_GPIO_Init(SPI1_SCK_GPIO_PORT, &gpio_init_struct);

        gpio_init_struct.Pin = SPI1_MISO_GPIO_PIN;
        gpio_init_struct.Alternate = SPI1_MISO_GPIO_AF;
        HAL_GPIO_Init(SPI1_MISO_GPIO_PORT, &gpio_init_struct);

        gpio_init_struct.Pin = SPI1_MOSI_GPIO_PIN;
        gpio_init_struct.Alternate = SPI1_MOSI_GPIO_AF;
        HAL_GPIO_Init(SPI1_MOSI_GPIO_PORT, &gpio_init_struct);

        // ======================= 添加 DMA 初始化 =======================
        /* 1. 使能 DMA1 时钟 */
        __HAL_RCC_DMA1_CLK_ENABLE();

        /* 2. 配置 SPI1 TX DMA (使用 DMA1 Stream 0) */
        hdma_spi1_tx.Instance                 = DMA1_Stream0;
        hdma_spi1_tx.Init.Request             = DMA_REQUEST_SPI1_TX;
        hdma_spi1_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;
        hdma_spi1_tx.Init.PeriphInc           = DMA_PINC_DISABLE;
        hdma_spi1_tx.Init.MemInc              = DMA_MINC_ENABLE;
        hdma_spi1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
        hdma_spi1_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
        hdma_spi1_tx.Init.Mode                = DMA_NORMAL;
        hdma_spi1_tx.Init.Priority            = DMA_PRIORITY_VERY_HIGH;
        hdma_spi1_tx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
        HAL_DMA_Init(&hdma_spi1_tx);
        __HAL_LINKDMA(hspi, hdmatx, hdma_spi1_tx);

        /* 3. 配置 SPI1 RX DMA (使用 DMA1 Stream 1) */
        hdma_spi1_rx.Instance                 = DMA1_Stream1;
        hdma_spi1_rx.Init.Request             = DMA_REQUEST_SPI1_RX;
        hdma_spi1_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
        hdma_spi1_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
        hdma_spi1_rx.Init.MemInc              = DMA_MINC_ENABLE;
        hdma_spi1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
        hdma_spi1_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
        hdma_spi1_rx.Init.Mode                = DMA_NORMAL;
        hdma_spi1_rx.Init.Priority            = DMA_PRIORITY_HIGH;
        hdma_spi1_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
        HAL_DMA_Init(&hdma_spi1_rx);
        __HAL_LINKDMA(hspi, hdmarx, hdma_spi1_rx);

        /* 4. 配置 DMA 和 SPI 的中断优先级并使能 (必须开启中断，HAL状态机才能正常流转) */
        HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);
        
        HAL_NVIC_SetPriority(DMA1_Stream1_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(DMA1_Stream1_IRQn);
        
        HAL_NVIC_SetPriority(SPI1_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(SPI1_IRQn);

        printf("SPI1_GPIO & DMA_Init!\r\n");
    }
}

void SPI1_SetSpeed(uint32_t speed)
{
    __HAL_SPI_DISABLE(&g_spi1_handle);
    g_spi1_handle.Instance->CFG1 &= ~SPI_CFG1_MBR_Msk;
    g_spi1_handle.Instance->CFG1 |= speed;
    __HAL_SPI_ENABLE(&g_spi1_handle);
}

uint8_t SPI1_ReadWriteByte(uint8_t txdata)
{
    uint8_t rxdata;
    if (HAL_SPI_TransmitReceive(&g_spi1_handle, &txdata, &rxdata, 1, 1000) != HAL_OK) return 0;
    return rxdata;
}

uint8_t SPI1_ReadByte(void) { return SPI1_ReadWriteByte(0XFF); }
void SPI1_WriteByte(uint8_t TxData) { SPI1_ReadWriteByte(TxData); }


// =========================================================================
// W5500 专用的 DMA 高速爆发(Burst)读写接口
// =========================================================================

void SPI1_ReadBurst(uint8_t *pBuffer, uint16_t len)
{
    // 【核心修复：避开 STM32H7 的 DTCM 陷阱】
    // 1. 当数据量很小（如读写寄存器、控制指令）时，配置 DMA 的开销比直接发还要大。
    // 2. 当指针指向 DTCM 内存区间 (0x20000000 - 0x2001FFFF) 时，DMA 物理上无法访问会引发死锁。
    if (len <= 32 || (((uint32_t)pBuffer & 0xFFFF0000) == 0x20000000))
    {
        // 降级为极速 CPU 轮询模式
        while (len-- > 0)
        {
            *pBuffer++ = SPI1_ReadWriteByte(0xFF);
        }
        return;
    }

    // 对于满足条件的大数据包（如你的算法大数组，存放于非 DTCM 区），使用 DMA
    HAL_SPI_Receive_DMA(&g_spi1_handle, pBuffer, len);
    
    // 阻塞等待 DMA 传输完成 (加入超时计数，防止网络拔线或静电导致的硬件死锁)
    uint32_t timeout = 0xFFFFFF;
    while (HAL_SPI_GetState(&g_spi1_handle) != HAL_SPI_STATE_READY && --timeout) {}

    // 【极其重要：STM32H7 Cache 一致性】
    SCB_InvalidateDCache_by_Addr((uint32_t *)((uint32_t)pBuffer & ~(uint32_t)0x1F), len + 32);
}

void SPI1_WriteBurst(uint8_t *pBuffer, uint16_t len)
{
    // 同理，如果变量位于 DTCM 栈内存中或者数据量较小，降级为轮询发送
    if (len <= 32 || (((uint32_t)pBuffer & 0xFFFF0000) == 0x20000000))
    {
        while (len-- > 0)
        {
            SPI1_ReadWriteByte(*pBuffer++);
        }
        return;
    }

    // 【极其重要：STM32H7 Cache 一致性】将 CPU 刚准备好的数据强制刷入物理内存
    SCB_CleanDCache_by_Addr((uint32_t *)((uint32_t)pBuffer & ~(uint32_t)0x1F), len + 32);

    HAL_SPI_Transmit_DMA(&g_spi1_handle, pBuffer, len);

    // 阻塞等待 DMA 传输完成
    uint32_t timeout = 0xFFFFFF;
    while (HAL_SPI_GetState(&g_spi1_handle) != HAL_SPI_STATE_READY && --timeout) {}
}


// =========================================================================
// DMA 与 SPI 的中断服务函数 (IRQ Handlers)
// =========================================================================
// 注意??：如果编译器报错 "Multiple definition of `DMA1_Stream0_IRQHandler`" 
// 说明你的 stm32h7xx_it.c 文件里已经存在空的这些函数，请去 stm32h7xx_it.c 中把它们删掉或注释掉！

void DMA1_Stream0_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_spi1_tx);
}

void DMA1_Stream1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_spi1_rx);
}

void SPI1_IRQHandler(void)
{
    HAL_SPI_IRQHandler(&g_spi1_handle);
}