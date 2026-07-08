#include "include.h"

#define local_port 5000 /*本机端口号*/

uint8_t remote_ipAddr[4] = {192, 168, 0, 112};
uint16_t remote_port = 6000;

static wiz_NetInfo NetConf = {
    {0x0c, 0x29, 0xab, 0x7c, 0x04, 0x02}, /*定义MAC地址*/
    {192, 168, 0, 88},                    /*本地ip地址*/
    {255, 255, 255, 0},                   /*默认子网掩码*/
    {192, 168, 0, 1},                     /*默认网关*/
    {0, 0, 0, 0},                         /*默认DNS*/
    NETINFO_STATIC                        /*静态IP*/
};

/**
 * @brief W5500初始化
 * @note 包括片选引脚的初始化，SPI1的初始化，W5500函数注册及初始化，网络配置
 */
void W5500_Init(void)
{
    u8 ar[16] = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}; /*收发缓冲区全部设置为2K*/
    short int flag = -1;

    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHB1PeriphClockCmd(W5500_CS_GPIO_CLK | W5500_RESET_GPIO_CLK, ENABLE);

    // 片选引脚初始化
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = W5500_CS_GPIO_PIN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_Init(W5500_CS_GPIO_PORT, &GPIO_InitStruct);
    W5500_CS = 1;

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource15, GPIO_AF_SPI1);

    // 复位引脚初始化
    GPIO_InitStruct.GPIO_Pin = W5500_RESET_GPIO_PIN;
    GPIO_Init(W5500_RESET_GPIO_PORT, &GPIO_InitStruct);
    W5500_RESET = 0;
    delay_ms(2);
    W5500_RESET = 1;
    delay_ms(2);

    // 初始化SPI1
    SPI1_Init();
    SPI1_SetSpeed(SPI_BaudRatePrescaler_2); /*84 / 4 = 21MHz / */

    // 注册 wizchip_conf中的相关函数
    // 注：若需要使用如W5100等，需在wizchip_conf.h文件中配置
    Register_W5500();

    // 初始化W5500
    flag = ctlwizchip(CW_INIT_WIZCHIP, ar);
    if (flag == 0)
    {
        printf("W5500 init finished ~ \r\n");
    }
    else
        printf("W5500 init error ! \r\n");

    // W5500网络配置
    W5500_ConfigNet();
}

void W5500_CS_Select(void) { W5500_CS = 0; }
void W5500_CS_DeSelect(void) { W5500_CS = 1; }

/**
 * @brief 注册相关函数
 */
void Register_W5500(void)
{
    W5500_CS = 1;
    reg_wizchip_cs_cbfunc(W5500_CS_Select, W5500_CS_DeSelect);    /*注册片选*/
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
    // 配置网络地址
    ctlnetwork(CN_SET_NETINFO, (void *)&NetConf);
    // 回读
    ctlnetwork(CN_GET_NETINFO, (void *)&conf);
    if (memcmp(&conf, &NetConf, sizeof(NetConf)) == 0)
    {
        printf("net configuration succes ~ \r\n");
        printf("conf.ip = %d.%d.%d.%d \r\n", conf.ip[0], conf.ip[1], conf.ip[2], conf.ip[3]);
    }
    else
    {
        printf("net configuration error ! \r\n");
    }
}

/**
 * @brief 设置超时时间，默认为200ms
 *
 * @param cnt 重试次数，默认为8
 * @param time 超时时间为：time * 100(μs)，默认为 2000*100=200(ms)
 */
void W5500_SetTimeout(u8 cnt, u16 time)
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
void W5500_Socket_TCP(u8 sn)
{
    u8 flag = 0;
    flag = socket(sn, Sn_MR_TCP, local_port, SF_TCP_NODELAY | SF_IO_NONBLOCK);
    if (flag == sn)
    {
        printf("socket configuration finish ~\r\n");
        setSn_KPALVTR(sn, 2);
    }
    else
    {
        printf("the socket error = %d \r\n", flag);
        printf("socket configuration error \r\n");
    }
}

/**
 * @brief 采用UDP连接
 */
void W5500_Socket_UDP(u8 sn)
{
    u8 flag = 0;
    flag = socket(sn, Sn_MR_UDP, local_port, SF_IO_NONBLOCK | SF_IO_NONBLOCK);
    if (flag)
    {
        printf("socket configuration finish \r\n");
    }
    else
    {
        printf("socket configuration error \r\n");
    }
}

void W5500_TCP_Connect(u8 sn)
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

/**
 * @brief TCP根据长度发送数据
 *
 * @param sn 发送的Socket号(0~7)
 * @param buf 发送的数据，8位的数组
 * @param len 发送数据长度，数组的个数
 * @return int32_t 发送的字节长度
 */
int32_t TCP_Send_Byte_Len(u8 sn, u8 *buf, u16 len)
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
int32_t TCP_Receive_Byte_Len(u8 sn, u8 *buf, u16 len)
{
    return recv(sn, buf, len);
}
