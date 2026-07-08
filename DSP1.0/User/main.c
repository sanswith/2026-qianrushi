#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/SDRAM/sdram.h"
#include "./BSP/MPU/mpu.h"
#include "./MALLOC/malloc.h"
#include "./BSP/NAND/ftl.h"
#include "./BSP/KEY/key.h"
#include "./BSP/NAND/nand.h"
#include "./USMART/usmart.h"
#include "./BSP/SDMMC/sdmmc_sdcard.h"
#include "./FATFS/exfuns/exfuns.h"
#include "./TEXT/fonts.h"
#include "./TEXT/text.h"
#include "./BSP/W5500/w5500_conf.h"
#include "arm_math.h"
#include "./DSP/detect_pattern.h"
#include <string.h>  // 【新增】：用于 memmove 内存平移

#define CHANNEL_NUMS 16
#define RX_BUFFER_SIZE 2048

// ==========================================================
// 【算法与传输核心参数调节区】
// ==========================================================
#define ALGO_LENGTH  512   // 算法处理的完整波形点数 (计算窗口)

// 【新增】：滑动窗口步长。决定了PC端波形的刷新率！
// 64代表：每收集64个新点就跑一次512点算法，并把这64个新结果发给PC。
// 越小越丝滑(单片机负荷大)，越大越卡顿(单片机负荷小)。
#define ALGO_UPDATE_STEP 64 

#define FRAME_LEN    (4 + CHANNEL_NUMS * 2) // 一帧原始数据的字节数：2(头) + 32(数据) + 2(尾)

// 1. 算法特征：波峰之间的最小间隔(点数)
#define ALGO_MIN_GAP 5

// 2. 算法特征：波峰之间的最大间隔(点数)
#define ALGO_MAX_GAP 200

// 3. 算法结果放大倍数
#define ALGO_AMP_SCALE 1.0
// ==========================================================

// ==========================================================
// === 时间测量 (DWT 高精度周期计数器) 寄存器定义 ===
// ==========================================================
#define DWT_CR      *(volatile uint32_t *)0xE0001000
#define DWT_CYCCNT  *(volatile uint32_t *)0xE0001004
#define DEM_CR      *(volatile uint32_t *)0xE000EDFC
#define LAR_UNLOCK  *(volatile uint32_t *)0xE0001FB0 // Cortex-M7 核心解锁寄存器


// 16通道原始数据缓存 (用于存放 double 类型供算法使用)
double *channel_rx_buffers[CHANNEL_NUMS]; 
uint32_t captured_points = 0; // 当前已累积的点数

// 算法输入指针数组
double* algo_input_ptrs[CHANNEL_NUMS];


uint8_t *tx_buffer;
int32_t rx_len = 0;
uint8_t *data_buffer;
int sn = 1;
// 全局累积计数器
uint32_t accumulated_bytes = 0;

void W5500_Transmit_Receive(void);
void W5500_Process_And_Transmit(void);
void W5500_Receive_Command(void);
void W5500_Main_Process(void);

// 初始化 DWT 计数器
void DWT_Init(void)
{
    DEM_CR |= 0x01000000;       // 使能 DWT 外设 Trace 功能
    LAR_UNLOCK = 0xC5ACCE55;    // 解除 DWT 寄存器锁 (针对 Cortex-M7 必须，如 STM32H7)
    DWT_CYCCNT = 0;             // 清零计数器
    DWT_CR |= 1;                // 开启计数器
}

// 初始化内存，将算法缓冲区分配到芯片内部 SRAM
void Buffer_Init(void) {
    for (int i = 0; i < CHANNEL_NUMS; i++) {
        channel_rx_buffers[i] = (double *)mymalloc(SRAMIN, ALGO_LENGTH * sizeof(double));
        
        if (channel_rx_buffers[i] == NULL) {
            printf("通道 %d 内部 SRAM 内存分配失败!\r\n", i);
            while(1); 
        }
        
        algo_input_ptrs[i] = channel_rx_buffers[i];
    }
    printf("16通道算法缓冲区已在内部 SRAM 中分配完毕。\r\n");
}

int main(void)
{
    uint32_t count = 0;
    uint8_t b = 1;
    sys_cache_enable();                 /* 打开L1-Cache */
    HAL_Init();                         /* 初始化HAL库 */
    sys_stm32_clock_init(160, 5, 2, 4); /* 设置时钟, 400Mhz */
    delay_init(400);                    /* 延时初始化 */
    usart_init(115200);                 /* 串口初始化 */
    usmart_dev.init(200);               /* 初始化 USMART */
    mpu_memory_protection();            /* 保护相关存储区域 */
    led_init();                         /* 初始化LED */
    key_init();                         /* 初始化按键 */
    sdram_init();                       /* 初始化SDRAM */
    
    DWT_Init();                         /* 初始化 DWT 计数器 */

    my_mem_init(SRAMIN);
    my_mem_init(SRAMEX);
    my_mem_init(SRAM12);
    my_mem_init(SRAM4);
    my_mem_init(SRAMDTCM);
    my_mem_init(SRAMITCM);

    sd_init();
    ftl_init();
        
    Buffer_Init();
    
    data_buffer = mymalloc(0, RX_BUFFER_SIZE);
    W5500_Init();

    W5500_TX_Link(sn);

    // 用于主循环测速的变量
    uint32_t loop_start_cycles = 0;
    uint32_t loop_end_cycles = 0;
    uint32_t loop_used_cycles = 0;
    uint32_t print_counter = 0;
    uint32_t max_cycles = 0;

    while (1)
    {
        loop_start_cycles = DWT_CYCCNT;

        W5500_RX_Link(sn);
        W5500_Receive_Command();

        // 运行核心处理流程
        W5500_Main_Process();

        loop_end_cycles = DWT_CYCCNT;
        loop_used_cycles = loop_end_cycles - loop_start_cycles;

        if (loop_used_cycles > max_cycles)
        {
            max_cycles = loop_used_cycles;
        }

        print_counter++;
        if (print_counter >= 10000)
        {
            float current_time_ms = (float)loop_used_cycles / 400000.0f;
            float max_time_ms = (float)max_cycles / 400000.0f;
            
            printf("[Main Loop] 待机单轮耗时: %.4f ms | 触发算法峰值耗时: %.4f ms\r\n", 
                    current_time_ms, max_time_ms);
            
            print_counter = 0;
            max_cycles = 0; 
        }
    }
}


void W5500_Receive_Command(void)
{
    uint8_t s_status;
    uint16_t rx_size;
    uint8_t cmd_byte = 0xEE; 
    int32_t ret;

    Register_W5500_TX_CS(); 
    s_status = getSn_SR(sn);

    rx_size = getSn_RX_RSR(sn);
    if (rx_size > 0) 
    {
        ret = recv(sn, &cmd_byte, 1);
        if (ret <= 0) return;

        printf("接收到指令: 0x%02X\r\n", cmd_byte);
        setSn_IR(sn, Sn_IR_RECV); 

        printf("准备切换到 RX 芯片...\r\n"); 
        
        Register_W5500_RX_CS(); 
        delay_us(50); 

        uint8_t rx_chip_status = getSn_SR(sn);
        if (rx_chip_status == SOCK_ESTABLISHED) 
        {
            printf("RX 芯片就绪，开始底层强发...\r\n");
            
            for (int i = 0; i < 10; i++) 
            {
                uint16_t ptr = getSn_TX_WR(sn);
                wiz_send_data(sn, &cmd_byte, 1);
                setSn_TX_WR(sn, ptr + 1);
                setSn_CR(sn, Sn_CR_SEND);
                while(getSn_CR(sn));
                
                printf("[%d] 手动指令已下达, 指针: 0x%04X\r\n", i, ptr);
                delay_ms(2); 
            }
            printf("发送序列操作结束。\r\n");
        }
        else 
        {
            printf("RX 芯片连接未就绪 (状态: 0x%02X), 无法转发\r\n", rx_chip_status);
        }
    }
}

void W5500_Transmit_Receive(void)
{
    Register_W5500_RX_CS();
    rx_len = getSn_RX_RSR(sn);

    if (rx_len > 0)
    {
        if (rx_len > RX_BUFFER_SIZE)
            rx_len = RX_BUFFER_SIZE;

        recv(sn, data_buffer, rx_len);
                
        Register_W5500_TX_CS();

        int32_t sent_len = 0;
        while (sent_len < rx_len)
        {
            int32_t ret = send(sn, data_buffer + sent_len, rx_len - sent_len);
            if (ret < 0)
            {
                break;
            }
            sent_len += ret;
        }
    }
}


// 根据你之前的代码推断，主频是 400MHz
#define CPU_FREQ_MHZ 400.0f 

void W5500_Main_Process(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    uint32_t t0_start = DWT->CYCCNT;

    uint16_t rx_size;
    uint8_t algo_trigger_flag = 0; 

    Register_W5500_RX_CS();
    rx_size = getSn_RX_RSR(sn);

    // 1. 接收并解析数据
    if (rx_size >= FRAME_LEN) 
    {
        if (rx_size > RX_BUFFER_SIZE) rx_size = RX_BUFFER_SIZE;
        recv(sn, data_buffer, rx_size);

        for (int i = 0; i <= (rx_size - FRAME_LEN); ) 
        {
            if (data_buffer[i] == 0xAA && data_buffer[i+1] == 0xBB &&
                data_buffer[i + FRAME_LEN - 2] == 0xBB && data_buffer[i + FRAME_LEN - 1] == 0xAA) 
            {
                if (captured_points < ALGO_LENGTH) 
                {
                    for (int ch = 0; ch < CHANNEL_NUMS; ch++) 
                    {
                        int offset = i + 2 + (ch * 2);
                        int16_t raw_val = (int16_t)((data_buffer[offset] << 8) | data_buffer[offset+1]);
                        channel_rx_buffers[ch][captured_points] = (double)raw_val;
                    }
                    captured_points++;
                }

                if (captured_points >= ALGO_LENGTH) 
                {
                    algo_trigger_flag = 1; 
                    i += FRAME_LEN; 
                    break; 
                }
                i += FRAME_LEN; 
            } 
            else 
            {
                i++; 
            }
        }
    }

    uint32_t t1_parse_end = DWT->CYCCNT;

    // 2. 执行算法处理
    if (algo_trigger_flag) 
    {
        double** result = detect_pattern_run((const double* const*)algo_input_ptrs, 
                                            CHANNEL_NUMS, 
                                            ALGO_LENGTH, 
                                            1, 
                                            ALGO_MIN_GAP,   
                                            ALGO_MAX_GAP);  

        uint32_t t2_algo_end = DWT->CYCCNT;

        if (result != NULL) 
        {
            Register_W5500_TX_CS();

            #define TX_BATCH_BUF_SIZE 1024 
            uint8_t tx_batch_buf[TX_BATCH_BUF_SIZE];
            uint16_t batch_offset = 0;

            float amp_scale = (float)ALGO_AMP_SCALE;

            // 【核心修改】：只发送刚刚算出来的这最新的一小截，保证画面是连贯向前推的
            for (int p = ALGO_LENGTH - ALGO_UPDATE_STEP; p < ALGO_LENGTH; p++) 
            {
                if (batch_offset + FRAME_LEN > TX_BATCH_BUF_SIZE) 
                {
                    send(sn, tx_batch_buf, batch_offset);
                    batch_offset = 0; 
                }

                uint8_t* current_frame = &tx_batch_buf[batch_offset];

                current_frame[0] = 0xAA; 
                current_frame[1] = 0xBB;

                for (int ch = 0; ch < CHANNEL_NUMS; ch++) 
                {
                    int mapped_ch = ch ^ 1; 
                    int16_t out_val = (int16_t)(result[ch][p] * amp_scale);
                    int offset = 2 + (mapped_ch << 1); 
                    
                    current_frame[offset] = (uint8_t)(out_val >> 8);
                    current_frame[offset + 1] = (uint8_t)(out_val & 0xFF);
                }

                current_frame[FRAME_LEN - 2] = 0xBB; 
                current_frame[FRAME_LEN - 1] = 0xAA;

                batch_offset += FRAME_LEN;
            }

            if (batch_offset > 0) 
            {
                send(sn, tx_batch_buf, batch_offset);
            }

            uint32_t t3_send_end = DWT->CYCCNT;

            free_detect_pattern_result(result, CHANNEL_NUMS);

            uint32_t t4_free_end = DWT->CYCCNT;

            // ================= 耗时差值计算与输出 =================
            // (可以选择注释掉下面的 printf 从而进一步提升极限流畅度)
            uint32_t cycles_parse = t1_parse_end - t0_start;
            uint32_t cycles_algo  = t2_algo_end  - t1_parse_end;
            uint32_t cycles_send  = t3_send_end  - t2_algo_end;
            uint32_t cycles_free  = t4_free_end  - t3_send_end;
            uint32_t cycles_total = t4_free_end  - t0_start;

            // printf("\r\n========== [程序分段耗时分析] ==========\r\n");
            // printf("1. SPI接收与解析: %10u 周期 | %8.3f ms\r\n", cycles_parse, cycles_parse / (CPU_FREQ_MHZ * 1000.0f));
            // printf("2. 核心算法计算 : %10u 周期 | %8.3f ms\r\n", cycles_algo,  cycles_algo  / (CPU_FREQ_MHZ * 1000.0f));
            // printf("3. 数据打包与发送: %10u 周期 | %8.3f ms\r\n", cycles_send,  cycles_send  / (CPU_FREQ_MHZ * 1000.0f));
            // printf("4. 内存释放清理 : %10u 周期 | %8.3f ms\r\n", cycles_free,  cycles_free  / (CPU_FREQ_MHZ * 1000.0f));
            // printf("----------------------------------------\r\n");
            // printf(">> 总计(含算法流): %10u 周期 | %8.3f ms\r\n", cycles_total, cycles_total / (CPU_FREQ_MHZ * 1000.0f));
            // printf("========================================\r\n");
        }
        else 
        {
            printf("算法返回空指针，请检查输入数据或参数！\r\n");
        }

        // ==========================================================
        // 【核心修改】：滑动窗口内存平移
        // ==========================================================
        for (int ch = 0; ch < CHANNEL_NUMS; ch++) 
        {
            // 将后部的数据整体往前平移，抛弃最老的 ALGO_UPDATE_STEP 个点
            memmove(&channel_rx_buffers[ch][0], 
                    &channel_rx_buffers[ch][ALGO_UPDATE_STEP], 
                    (ALGO_LENGTH - ALGO_UPDATE_STEP) * sizeof(double));
        }

        // 将指针回退 ALGO_UPDATE_STEP 个位置，以接收新数据
        captured_points = ALGO_LENGTH - ALGO_UPDATE_STEP; 

        Register_W5500_RX_CS(); 
    }
}