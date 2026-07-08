项目名称：阵列涡流检测系统

一、项目简介

本工程是基于 STM32F407ZG 的阵列涡流检测下位机固件，负责完成激励配置、通道切换、
采样采集、特征提取以及通过网口或串口输出检测结果。

工程主循环位于 `USER/main.c`，核心处理流程为：

1. 接收控制指令
2. 执行数据采集
3. 提取特征值
4. 按当前传输模式输出结果

二、硬件与平台

1. MCU：STM32F407ZG
2. 开发环境：Keil uVision 5
3. 工程文件：`USER/Template.uvprojx`
4. 默认串口波特率：115200
5. 主要硬件模块：
   - AD9959：激励信号发生
   - AD7616：数据采集
   - CD74HC4067：通道切换
   - 编码器接口
   - W5500：TCP 通信

三、核心流程

程序启动后会完成以下初始化：

1. 串口初始化
2. AD9959 初始化
3. AD7616 初始化
4. CD74HC4067 初始化
5. 编码器初始化
6. 定时器与 PWM 初始化
7. 若当前模式为 TCP，则初始化 W5500 并建立 socket

主循环中根据 `transform_state` 在两种模式之间切换：

1. `TCP_STATE`
   - 接收 TCP 指令
   - 进行采集、特征提取与网口发送
2. `USART_STATE`
   - 接收串口指令
   - 进行采集、特征提取与串口发送

四、主要目录说明

1. `USER/`
   - 主函数、工程入口、中断与系统配置
2. `HARDWARE/AD9959/`
   - 激励源控制
3. `HARDWARE/AD7616/`
   - 采集芯片驱动
4. `HARDWARE/Data_Processing/`
   - 校零、采集、特征提取、指令接收
5. `HARDWARE/Channel/`
   - 输出模式选择与结果分发
6. `HARDWARE/W5500/`、`HARDWARE/SOCKET/`、`HARDWARE/WIZCHIP/`
   - 网络通信相关驱动

五、模式说明

1. 默认模式
   - `USER/main.c` 中默认配置为 `TCP_STATE`
2. 网口模式
   - 通过 W5500 建立 TCP 通信
   - 适合与上位机进行实时在线传输
3. 串口模式
   - 通过串口发送结果
   - 适合单板调试和基础联机测试

六、串口控制指令

根据现有 `配置说明.md` 与代码逻辑，串口侧主要使用以下命令：

1. 校零
   - 发送十六进制：`00`
2. 切换到网口模式
   - 发送十六进制：`0F`
3. 修改激励频率
   - 指令头：`FF`
   - 后续携带 4 个字节的频率参数

示例：

1. 1 MHz
   - `FF 01 00 00 00`
2. 600 kHz
   - `FF 00 60 00 00`

实际联调时请以 `Instruction_Receiving_Usart(...)` 的实现为准。

七、编译与下载

1. 使用 Keil 打开：`USER/Template.uvprojx`
2. 目标芯片：`STM32F407ZG`
3. 当前工程配置：
   - Device Pack：`Keil.STM32F4xx_DFP.2.15.0`
   - ARM Compiler 5
4. 编译后可生成：
   - AXF
   - HEX

八、调试建议

1. 先确认 AD9959、AD7616 与 W5500 硬件连接正常
2. 若无法通过网口联机，先切换到串口模式检查指令链路
3. 若特征值异常，优先检查：
   - 校零是否执行
   - 通道切换是否正确
   - 采样时序与 PWM 配置是否匹配
   - `Feature_Extraction()` 输出是否符合预期

九、备注

1. 本工程基于 STM32F4 模板工程扩展而来，部分文件名仍沿用 `Template` 命名。
2. 阅读代码时建议优先从以下文件入手：
   - `USER/main.c`
   - `HARDWARE/Data_Processing/Data_Processing.c`
   - `HARDWARE/Channel/Channel.c`