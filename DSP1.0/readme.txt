项目名称：DSP1.0

一、项目简介

本工程是基于 STM32H743IITx 的 16 通道涡流信号采集与在线处理固件，使用 W5500 进行网络通信，
在单片机端完成原始数据接收、滑动窗口缓存、特征算法计算以及结果回传。

当前工程已经不是原始的 LCD 演示例程，主业务逻辑位于 `User/main.c`，核心特征提取算法位于
`Middlewares/DSP/detect_pattern.c`。

二、硬件与平台

1. MCU：STM32H743IITx
2. 开发环境：Keil uVision 5
3. 工程目标：`Projects/MDK-ARM/atk_h743.uvprojx`
4. 通信芯片：W5500
5. 主要外设：
   - USART1（115200）
   - SDRAM
   - SDMMC / NAND / FATFS（工程中已集成相关组件）
   - W5500 以太网接口

三、核心功能

1. 通过 W5500 接收外部发送的原始采样数据
2. 按 16 通道组织输入数据
3. 使用滑动窗口缓存算法输入序列
4. 当缓存长度满足条件后执行 `detect_pattern_run(...)`
5. 输出处理后的结果并通过网络回传上位机
6. 在串口输出运行状态、指令接收情况和主循环耗时
7. 当前算法框架支持后续接入边缘 AI、轻量推理模型或智能特征判别模块，用于进一步提升信号处理、特征识别与在线分析能力

四、当前算法相关参数

以下参数定义在 `User/main.c` 中，可按调试需要修改：

1. `CHANNEL_NUMS = 16`
   - 采集通道数为 16
2. `ALGO_LENGTH = 512`
   - 单次算法处理窗口长度为 512 点
3. `ALGO_UPDATE_STEP = 64`
   - 每新增 64 个点触发一次滑窗更新
4. `ALGO_MIN_GAP = 5`
   - 波峰最小间隔
5. `ALGO_MAX_GAP = 200`
   - 波峰最大间隔
6. `ALGO_AMP_SCALE = 1.0`
   - 算法结果幅值缩放系数

五、主要目录说明

1. `User/`
   - 主循环、网络处理流程、缓存管理、性能统计
2. `Middlewares/DSP/`
   - 特征提取算法 `detect_pattern`
3. `Drivers/`
   - 芯片底层驱动、板级支持包、系统初始化代码
4. `Projects/MDK-ARM/`
   - Keil 工程文件
5. `Output/`
   - 编译输出目录（汇总仓库中默认不提交构建产物）

六、编译与下载

1. 使用 Keil 打开：`Projects/MDK-ARM/atk_h743.uvprojx`
2. 选择目标：`DSP W5500`
3. 检查芯片包与编译器版本：
   - Device Pack：`Keil.STM32H7xx_DFP.4.0.0`
   - ARM Compiler 5
4. 编译通过后下载到目标板，串口默认波特率为 115200。

七、调试建议

1. 先确认 W5500 链路是否正常建立
2. 观察串口是否打印指令接收与耗时信息
3. 若算法输出异常，优先检查：
   - 通道映射是否正确
   - 输入帧长度是否匹配
   - `ALGO_LENGTH` 与上位机发送节奏是否一致
   - 滑窗步长 `ALGO_UPDATE_STEP` 是否过大或过小

八、备注

1. 本工程由 H743 平台示例工程演化而来，部分目录仍保留原始 BSP 与中间件结构。
2. 阅读代码时请以 `User/main.c`、`Middlewares/DSP/detect_pattern.c` 以及 W5500 相关文件为主。