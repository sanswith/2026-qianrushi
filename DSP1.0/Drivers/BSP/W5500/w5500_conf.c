#include "./BSP/W5500/w5500_conf.h"

extern SPI_HandleTypeDef g_spi1_handle; 

#define PHYCFGR_ADDR_H 0x00
#define PHYCFGR_ADDR_L 0x2E
#define W5500_COMMON_R 0x00

#define tx_local_port 5000 /*本机端口号*/
#define rx_local_port 6000

uint8_t remote_ipAddr[4] = {192, 168, 0, 112};
uint16_t remote_port = 6000;

// static wiz_NetInfo NetConf = {
//     {0x0c, 0x29, 0xab, 0x7c, 0x04, 0x02}, /*定义MAC地址*/
//     {192, 168, 0, 88},                    /*本地ip地址*/
//     {255, 255, 255, 0},                   /*默认子网掩码*/
//     {192, 168, 0, 1},                     /*默认网关*/
//     {0, 0, 0, 0},                         /*默认DNS*/
//     NETINFO_STATIC                        /*静态IP*/
// };

static wiz_NetInfo NetConf_TX = {
    {0x0c, 0x29, 0xab, 0x7c, 0x04, 0x02}, {192, 168, 0, 88}, {255, 255, 255, 0}, {192, 168, 0, 1}, {0, 0, 0, 0}, NETINFO_STATIC};

static wiz_NetInfo NetConf_RX = {
    {0x0c, 0x29, 0xab, 0x7c, 0x04, 0x03}, {192, 168, 0, 112}, {255, 255, 255, 0}, {192, 168, 0, 1}, {0, 0, 0, 0}, NETINFO_STATIC};

enum W5500_CS_STATE W5500_CS_State;

/**
 * @brief W5500初始化
 * @note 包括片选引脚的初始化，SPI1的初始化，W5500函数注册及初始化，网络配置
 */
void W5500_Init(void)
{
    uint8_t ar[16] = {
        0, 16, 0, 0, 0, 0, 0, 0, // TX: Socket 1 占用全部 16KB
        0, 16, 0, 0, 0, 0, 0, 0  // RX: Socket 1 占用全部 16KB
    };
    short int flag = -1;

    GPIO_InitTypeDef GPIO_InitStruct;

    W5500_TX_CS_GPIO_CLK_ENABLE();
    W5500_TX_RESET_GPIO_CLK_ENABLE();
    W5500_RX_CS_GPIO_CLK_ENABLE();
    W5500_RX_RESET_GPIO_CLK_ENABLE();

    // 片选引脚初始化
    // GPIO_InitStruct.Alternate = W5500_CS_GPIO_AF;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin = W5500_TX_CS_GPIO_PIN;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(W5500_TX_CS_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = W5500_RX_CS_GPIO_PIN;
    HAL_GPIO_Init(W5500_RX_CS_GPIO_PORT, &GPIO_InitStruct);

    W5500_TX_CS_HIGH();
    W5500_RX_CS_HIGH();

    // 复位引脚初始化
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin = W5500_TX_RESET_GPIO_PIN;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(W5500_TX_RESET_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = W5500_RX_RESET_GPIO_PIN;
    HAL_GPIO_Init(W5500_RX_RESET_GPIO_PORT, &GPIO_InitStruct);

    W5500_TX_RESET_LOW();
    W5500_RX_RESET_LOW();
    delay_ms(2);

    W5500_TX_RESET_HIGH();
    W5500_RX_RESET_HIGH();
    delay_ms(200);

    // 初始化SPI1
    SPI1_Init();
    /* 实际时钟为 50MHz / 5 * 160 / 4 / SPI_BAUDRATEPRESCALER_4 = 50MHz*/
    SPI1_SetSpeed(SPI_BAUDRATEPRESCALER_4);

    printf("************************************\r\n");

    // 注册 wizchip_conf中的相关函数
    // 注：若需要使用如W5100等，需在wizchip_conf.h文件中配置
    /* 发送端注册 */
    Register_W5500_TX_CS();
    Register_W5500_SPI();

    if (W5500_CS_State == W5500_TX)
    {
        uint8_t ver = getVERSIONR();
        printf("W5500 VERSIONR = 0x%02X\r\n", ver);

        // 初始化W5500
        flag = ctlwizchip(CW_INIT_WIZCHIP, ar);
        if (flag == 0)
        {
            printf("W5500 TX init finished ~ \r\n");
        }
        else
            printf("W5500 TX init error ! \r\n");

        // W5500网络配置
        W5500_ConfigNet();
        printf("************************************\r\n");
    }

    /* 接收端注册 */
    Register_W5500_RX_CS();
    Register_W5500_SPI();

    if (W5500_CS_State == W5500_RX)
    {
        uint8_t ver = getVERSIONR();
        printf("W5500 VERSIONR = 0x%02X\r\n", ver);

        // 初始化W5500
        flag = ctlwizchip(CW_INIT_WIZCHIP, ar);
        if (flag == 0)
        {
            printf("W5500 RX init finished ~ \r\n");
        }
        else
            printf("W5500 RX init error ! \r\n");

        // W5500网络配置
        W5500_ConfigNet();
        printf("************************************\r\n");
    }
}

void W5500_TX_CS_Select(void) { W5500_TX_CS_LOW(); }
void W5500_TX_CS_DeSelect(void) { W5500_TX_CS_HIGH(); }

void W5500_RX_CS_Select(void) { W5500_RX_CS_LOW(); }
void W5500_RX_CS_DeSelect(void) { W5500_RX_CS_HIGH(); }

/**
 * @brief 注册TX片选
 */
void Register_W5500_TX_CS(void)
{
    W5500_CS_State = W5500_TX;
    W5500_TX_CS_HIGH();
    reg_wizchip_cs_cbfunc(W5500_TX_CS_Select, W5500_TX_CS_DeSelect); /*注册片选*/
}

/**
 * @brief 注册RX片选
 */
void Register_W5500_RX_CS(void)
{
    W5500_CS_State = W5500_RX;
    W5500_RX_CS_HIGH();
    reg_wizchip_cs_cbfunc(W5500_RX_CS_Select, W5500_RX_CS_DeSelect); /*注册片选*/
}

/**
 * @brief 注册相关函数
 */
void Register_W5500_SPI(void)
{
    reg_wizchip_spi_cbfunc(SPI1_ReadByte, SPI1_WriteByte);        /*注册读写单字节函数*/
    reg_wizchip_spiburst_cbfunc(SPI1_ReadBurst, SPI1_WriteBurst); /*注册读写指定长度函数*/
    printf("register finished ~ \r\n");
}

/**
 * @brief 配置网络
 * @param NetConf: 用于设置本机相关网络参数
 * @param conf: 回传的网络参数，与设定参数进行比较判断是否成功设定
 */
void W5500_ConfigNet(void)
{
    wiz_NetInfo conf;
    if (W5500_CS_State == W5500_TX)
    {
        // 配置网络地址
        ctlnetwork(CN_SET_NETINFO, (void *)&NetConf_TX);
        // 回读
        ctlnetwork(CN_GET_NETINFO, (void *)&conf);
        if (memcmp(&conf, &NetConf_TX, sizeof(NetConf_TX)) == 0)
        {
            printf("net tx configuration success ~ \r\n");
            printf("conf.ip = %d.%d.%d.%d \r\n", conf.ip[0], conf.ip[1], conf.ip[2], conf.ip[3]);
        }
        else
        {
            printf("net configuration error ! \r\n");
        }
    }
    else if (W5500_CS_State == W5500_RX)
    {
        // 配置网络地址
        ctlnetwork(CN_SET_NETINFO, (void *)&NetConf_RX);
        // 回读
        ctlnetwork(CN_GET_NETINFO, (void *)&conf);
        if (memcmp(&conf, &NetConf_RX, sizeof(NetConf_RX)) == 0)
        {
            printf("net rx configuration success ~ \r\n");
            printf("conf.ip = %d.%d.%d.%d \r\n", conf.ip[0], conf.ip[1], conf.ip[2], conf.ip[3]);
        }
        else
        {
            printf("net configuration error ! \r\n");
        }
    }
}

/**
 * @brief 设置超时时间，默认为200ms
 *
 * @param cnt 重试次数，默认为8
 * @param time 超时时间为：time * 100(μs)，默认为 2000*100=200(ms)
 */
void W5500_SetTimeout(uint8_t cnt, uint16_t time)
{
    wiz_NetTimeout to;
    to.retry_cnt = 8;
    to.time_100us = 2000;
    to.retry_cnt = cnt;
    to.time_100us = time;
    wizchip_settimeout(&to);
}

/**
 * @brief 采用TCP连接
 */
void W5500_Socket_TCP(uint8_t sn)
{
    int flag = 0;
    if (W5500_CS_State == W5500_TX)
    {
        flag = socket(sn, Sn_MR_TCP, tx_local_port, SF_TCP_NODELAY | SF_IO_NONBLOCK);
    }
    else if (W5500_CS_State == W5500_RX)
    {
        flag = socket(sn, Sn_MR_TCP, rx_local_port, SF_TCP_NODELAY | SF_IO_NONBLOCK);
    }

    if (flag == sn)
    {
        printf("socket configuration finish ~\r\n");
        setSn_KPALVTR(sn, 2);
    }
    else
    {
        // printf("the socket error = %d \r\n", flag);
        // printf("socket configuration error \r\n");
    }
}

void W5500_TX_Socket_TCP(uint8_t sn)
{
    Register_W5500_TX_CS();
    W5500_Socket_TCP(sn);
}

void W5500_RX_Socket_TCP(uint8_t sn)
{
    Register_W5500_RX_CS();
    W5500_Socket_TCP(sn);
}

/**
 * @brief 采用UDP连接
 */
void W5500_Socket_UDP(uint8_t sn)
{
    uint8_t flag = 0;
    if (W5500_CS_State == W5500_TX)
    {
        flag = socket(sn, Sn_MR_UDP, tx_local_port, SF_IO_NONBLOCK | SF_IO_NONBLOCK);
    }
    else if (W5500_CS_State == W5500_RX)
    {
        flag = socket(sn, Sn_MR_UDP, rx_local_port, SF_TCP_NODELAY | SF_IO_NONBLOCK);
    }

    if (flag)
    {
        printf("socket configuration finish \r\n");
    }
    else
    {
        printf("socket configuration error \r\n");
    }
}

void W5500_TCP_Connect(uint8_t sn)
{
    int8_t flag = 0;
    flag = connect(sn, remote_ipAddr, remote_port);
    switch (flag)
    {
    case SOCK_OK:
        printf("socket连接成功\r\n");
        break;

    case SOCKERR_SOCKNUM:
        printf("无效的socket号\r\n");
        break;

    case SOCKERR_SOCKMODE:
        printf("socket模式无效\r\n");
        break;
    case SOCKERR_SOCKINIT:
        printf("未初始化socket\r\n");
        W5500_Socket_TCP(sn);
        break;

    case SOCKERR_IPINVALID:
        printf("IP地址错误\r\n");
        break;
    case SOCKERR_PORTZERO:
        printf("port参数为0\r\n");
        break;

    case SOCKERR_TIMEOUT:
        printf("连接超时\r\n");
        break;
    case SOCK_BUSY:
        printf("非阻塞模式\r\n");
        break;

    default:
        break;
    }
}

void W5500_TX_TCP_Connect(uint8_t sn)
{
    Register_W5500_TX_CS();
    W5500_TCP_Connect(sn);
}

void W5500_RX_TCP_Connect(uint8_t sn)
{
    Register_W5500_RX_CS();
    W5500_TCP_Connect(sn);
}

uint8_t W5500_TX_State(uint8_t sn)
{
    Register_W5500_TX_CS();
    return getSn_SR(sn);
}

uint8_t W5500_RX_State(uint8_t sn)
{
    Register_W5500_RX_CS();
    return getSn_SR(sn);
}

// ?? main.c ? spi.c ???? SPI ??
extern SPI_HandleTypeDef hspi1; 

// ?? PHYCFGR ?????
#define PHYCFGR_ADDR_H 0x00
#define PHYCFGR_ADDR_L 0x2E
#define W5500_COMMON_R 0x00

// 引用 main.c 或 spi.c 中定义的 SPI 句柄
extern SPI_HandleTypeDef hspi1; 

// 定义 PHYCFGR 寄存器地址
#define PHYCFGR_ADDR_H 0x00
#define PHYCFGR_ADDR_L 0x2E
#define W5500_COMMON_R 0x00



/**
 * @brief TCP Server 开始监听
 */
void W5500_TCP_Listen(uint8_t sn)
{
    int8_t flag = listen(sn);
    if (flag == SOCK_OK)
    {
        printf("Socket %d: 进入Listen模式，等待Client连接...\r\n", sn);
    }
    else
    {
        printf("Socket %d: Listen失败，错误码: %d\r\n", sn, flag);
    }
}

void W5500_RX_TCP_Listen(uint8_t sn)
{
    Register_W5500_RX_CS();
    W5500_TCP_Listen(sn);
}

void W5500_TX_Link(uint8_t sn)
{
    uint8_t W5500_State;
    while ((W5500_State = W5500_TX_State(sn)) != SOCK_ESTABLISHED)
    {
        switch (W5500_State)
        {
        case SOCK_CLOSED:
            W5500_TX_Socket_TCP(sn);
            break;

        case SOCK_INIT:
            W5500_TX_TCP_Connect(sn);
            break;

        default:
            break;
        }
    }
}

// void W5500_RX_Link(uint8_t sn)
// {
//     uint8_t W5500_State;
//     while ((W5500_State = W5500_RX_State(sn)) != SOCK_ESTABLISHED)
//     {
//         switch (W5500_State)
//         {
//         case SOCK_CLOSED:
//             W5500_RX_Socket_TCP(sn);
//             break;

//         case SOCK_INIT:
//             W5500_RX_TCP_Connect(sn);
//             break;

//         default:
//             break;
//         }
//     }
// }


/**
 * @brief 专用函数：在 RX 芯片上下文中读取 PHYCFGR
 */
uint8_t W5500_Read_PHYCFGR_RX_Raw(void)
{
    uint8_t tx_buf[3];
    uint8_t rx_data = 0;

    // 1. 准备指令：地址 + 控制位(读通用寄存器)
    tx_buf[0] = PHYCFGR_ADDR_H;
    tx_buf[1] = PHYCFGR_ADDR_L;
    tx_buf[2] = W5500_COMMON_R;

    // 2. 手动拉低 RX 片选 (使用你代码中定义的函数)
    W5500_RX_CS_Select(); 

    // 3. 发送 3 字节头
    HAL_SPI_Transmit(&g_spi1_handle, tx_buf, 3, 100);

    // 4. 接收 1 字节数据
    HAL_SPI_Receive(&g_spi1_handle, &rx_data, 1, 100);

    // 5. 拉高 RX 片选
    W5500_RX_CS_DeSelect();

    return rx_data;
}

void W5500_RX_Link(uint8_t sn)
{
    // W5500_RX_State 内部已经包含了 Register_W5500_RX_CS()
    uint8_t W5500_State = W5500_RX_State(sn);
		uint8_t phy_status;
	
    switch (W5500_State)
    {
    case SOCK_CLOSED:
        W5500_RX_Socket_TCP(sn);
        printf("RX Socket Opened, Port: %d\r\n", rx_local_port);
        break;

    case SOCK_INIT:
        W5500_RX_TCP_Listen(sn); // 执行 listen 指令
        break;

    case SOCK_LISTEN:
//        printf("正在监听 ~ \r\n");
					// 1. 读取 PHY 状态
					phy_status = W5500_Read_PHYCFGR_RX_Raw();

					// 2. 解析并打印状态
					printf("[RX Listen] Waiting for Client... ");
					
					// Bit 0: Link Status (1=Up, 0=Down)
					if (phy_status & 0x01) 
					{
							printf("Phy: Linked | ");
							// Bit 1: Speed (1=100M, 0=10M)
							if (phy_status & 0x02) printf("Speed: 100M | ");
							else                   printf("Speed: 10M  | ");
							
							// Bit 2: Duplex (1=Full, 0=Half)
							if (phy_status & 0x04) printf("Duplex: Full\r\n");
							else                   printf("Duplex: Half\r\n");
					} 
					else 
					{
							printf("Phy: Disconnected (Check Cable!)\r\n");
							// 调试建议：如果这里一直显示 Disconnected，说明硬件有问题
					}
        break;

    case SOCK_CLOSE_WAIT:
        printf("PC disconnected, closing socket...\r\n");
        disconnect(sn);
        break;

    case SOCK_FIN_WAIT:
    case SOCK_TIME_WAIT:
    case SOCK_LAST_ACK:
        // 状态异常处理，直接关闭
        close(sn);
        break;

    default:
        break;
    }
}

/**
 * @brief TCP根据长度发送数据
 *
 * @param sn 发送的Socket号(0~7)
 * @param buf 发送的数据，8位的数组
 * @param len 发送数据长度，数组的个数
 * @return int32_t 发送的字节长度
 */
int32_t TCP_Send_Byte_Len(uint8_t sn, uint8_t *buf, uint16_t len)
{
    return send(sn, buf, len);
}

/**
 * @brief TCP接收数据
 *
 * @param sn Socket(0~7)
 * @param buf 接收数组
 * @param len 数组长度
 * @return int32_t 接收的字节长度
 */
int32_t TCP_Receive_Byte_Len(uint8_t sn, uint8_t *buf, uint16_t len)
{
    return recv(sn, buf, len);
}
