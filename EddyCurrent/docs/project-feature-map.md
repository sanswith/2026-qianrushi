# drawLine 项目功能地图

> 任何 AI 或开发者在制定方案前，建议先阅读本文件，用于定位当前功能涉及的目录、关键文件与主要调用链路。
>
> 推荐阅读顺序：
>
> 1. `docs/project-maintenance-guide.md`
> 2. 本文件 `docs/project-feature-map.md`
> 3. 若任务涉及复杂专题，再按需阅读对应专题文档
>
> 同一会话内若上述文档已读且内容未变化，应直接复用已建立的上下文，仅对新增范围做增量补读。

---

## 1. 文档定位

本文件用于建立“功能 → 目录 → 文件”的映射关系，帮助后续 AI 或开发者：

- 快速找到某项功能落在哪个目录
- 快速找到某条功能链路涉及哪些关键文件
- 在修改后及时补充项目功能说明，降低后续理解成本

本文件是**长期维护文档**，不应像计划文件那样频繁整篇重写，而应随着项目变化持续增量更新。

若当前会话已经完成本文件阅读并已定位到相关目录/文件，后续应优先进入相关源码或当前任务方案，不应反复重新通读本文件。

---

## 2. 项目总览

`drawLine` 是一个基于 Qt6/CMake 的桌面应用，当前核心能力包括：

- 串口连接与实时采集
- 多通道实时曲线显示
- C 扫图像显示
- CSV 历史数据导入与浏览
- 图像 / CSV 导出
- 存储路径设置与目录管理

当前项目整体分为：

- `ui/`：界面与装配层
- `controllers/`：业务编排层
- `data/`：数据与存储层
- `display/`：显示绘制层
- `serial/`：串口通信层
- `style/`：视觉样式层
- `docs/`：维护文档层
- `scripts/`：项目辅助脚本层

---

## 3. 目录级功能说明

### 3.1 根目录

负责工程入口、构建配置与资源注册。

关键文件：

- `AppStyle.h/.cpp`
  - 应用样式初始化与统一管理
  - 提供主题切换、调色板、控件样式表等静态方法
  - 所有 UI 组件的样式应统一从此处获取

修改提示：

- 如果需求涉及全局样式、主题切换、控件外观，优先看这里
- 不应直接在各 UI 文件中硬编码样式

---

### 3.8 `docs/`

职责：

- 项目维护文档、功能地图与专题记忆
- 用于沉淀后续 AI / 开发者需要优先掌握的上下文

关键文件：

- `README.md`：文档导航入口
- `project-maintenance-guide.md`：维护基线文档（AI 首读）
- `project-feature-map.md`：功能地图文档
- `architecture-refactor-memory.md`：架构重构专题文档
- `storage-path-settings-memory.md`：存储路径设置专题文档
- `packaging.md`：打包发布专题文档

---

### 3.9 `scripts/`

职责：

- 项目辅助脚本
- Windows 发布打包、构建辅助或后续维护自动化脚本

关键文件：

- `package_release.bat`
  - Windows 一键打包脚本
  - 负责 Release 构建、安装目录收集与 NSIS 安装包生成

---

### 3.10 `icons/`

职责：

- 应用图标与图像资源

关键文件：

- `applog.ico`：Windows 应用图标（ICO 格式）
- `applog.jpg`：应用图标（JPG 格式，用于 Qt 资源系统）

---

### 3.11 `ElaWidgetTools/`

职责：

- UI 组件库/依赖源码目录
- 提供 ElaWindow、ElaApplication、ElaNavigationBar 等 UI 组件

修改提示：

- 除非任务明确要求，一般不优先在该目录修改业务代码
- 如需使用新的 Ela 组件，先查看此目录下是否已有实现

- `main.cpp`
  - 程序入口，负责启动应用与主窗口。
- `CMakeLists.txt`
  - 主构建脚本，决定项目如何编译、链接与打包。
- `resources.qrc`
  - Qt 资源清单。
- `appicon.rc`
  - Windows 应用图标资源定义。
- `mainwindow.ui`
  - ~~Qt Designer 设计文件~~（当前项目不存在此文件，已弃用）
  - 当前项目完全采用代码方式构建 UI，主窗口装配通过 `ui/mainwindow.h/.cpp` 实现。

相关脚本：

- `scripts/package_release.bat`
  - Windows 一键打包脚本。
  - 负责 Release 构建、安装目录收集与 NSIS 安装包生成。

---

### 3.2 `ui/`

职责：

- 页面布局
- 用户输入采集
- 发出交互信号
- 主窗口装配与页面切换

关键文件：

- `mainwindow.h/.cpp`
  - 主窗口与装配根。
  - 负责创建页面、控制器、建立依赖关系与接线，不应重新堆积复杂业务。
- `ConnectionPanel.h/.cpp`
  - 串口连接与采集控制入口 UI。
- `ParameterPanel.h/.cpp`
  - 参数输入、量程控制、通道显示控制、导出触发入口。
  - 其中“通道显示”的“全部显示 / 全部隐藏”与“快捷操作”的“导出图像 / 打开目录”按钮，已切换为专用主题按钮样式，和通用 `chipButton` 分开维护。
- `FeatureListPanel.h/.cpp`
  - 自适应量程、自动校准等特性开关与参数入口。
- `DataLoadPanel.h/.cpp`
  - CSV 文件选择与导入入口，只表达“用户想加载文件”。
- `SettingsPanel.h/.cpp`
  - 设置页，负责存储路径展示/输入、启动时功能开关展示、按钮触发，以及向上层报告“用户已编辑但尚未保存”的输入变化。
- `DisplayPanel.h/.cpp`
  - 显示区域容器，承载曲线图、C 扫与历史滚动交互部件。
- `SideNavBar.h/.cpp`
  - 左侧导航与主要功能切换入口。

修改提示：

- 如果需求是“增加一个按钮/输入项/显示控件”，通常先看 `ui/`
- 如果需求是“点击之后的业务流程”，通常不应只改 `ui/`

---

### 3.3 `controllers/`

职责：

- 把 UI 意图组织成业务流程
- 协调数据层、显示层、串口层
- 承接原本容易堆在 `MainWindow` 中的业务逻辑

关键文件：

- `AcquisitionController.h/.cpp`
  - 采集生命周期控制：开始、停止、接收帧后写入与刷新。
- `AutoCalibrationController.h/.cpp`
  - 自动校准开关、阈值、持续时间、运行态与触发逻辑。
- `DisplayRangeController.h/.cpp`
  - 手动量程 / 自适应量程控制与应用。
- `ImportController.h/.cpp`
  - CSV 导入后的业务组织、帧源切换与历史浏览恢复。
- `ViewStateController.h/.cpp`
  - 历史窗口、x 轴范围、滚动浏览与帧源统一消费。
- `StorageSettingsController.h/.cpp`
  - 存储路径保存、校验、采集文件重绑定。
- `SettingsCoordinator.h/.cpp`
  - 设置页 UI 协调、目录对话框流程组织、已保存路径/启动功能开关回填与未保存变更状态跟踪。
- `ExportManager.h/.cpp`
  - 图像 / CSV 导出与导出目录处理。

修改提示：

- 如果需求涉及“按钮触发之后的一串流程”，优先看这里
- 如果发现新逻辑想加进 `MainWindow`，先检查这里是否已有合适控制器可承接

---

### 3.4 `data/`

职责：

- 采集数据与导入数据持有
- 通道状态管理
- CSV 读取/写入
- 存储路径持久化与目录校验
- 对上层提供统一帧源抽象

关键文件：

- `SessionDataStore.h/.cpp`
  - 采集态会话数据仓库，负责实时帧缓存、CSV 写入、当前会话文件维护。
- `ImportedSessionData.h/.cpp`
  - 导入态数据仓库，负责导入文件帧缓存与范围读取。
- `CsvFrameFileReader.h/.cpp`
  - CSV 文件解析工具，负责全量或区间读取。
- `IFrameSource.h`
  - 统一帧数据源接口，供采集态与导入态共享消费方式。
- `FrameRecord.h`
  - 单帧记录结构定义。
- `StoragePathManager.h/.cpp`
  - CSV / 图像目录读取、保存、启动功能开关持久化、默认值与目录校验基础设施。
- `ChannelModel.h/.cpp`
  - 通道数量、颜色、可见性等状态模型。
- `ChannelManager.h/.cpp`
  - 通道集合管理辅助层。

修改提示：

- 如果需求涉及“数据存在哪里、如何读写、如何抽象数据源”，优先看这里
- 如果只是 UI 行为问题，一般不应从这里入手

---

### 3.5 `display/`

职责：

- 曲线图显示
- C 扫显示
- 显示窗口内数据范围计算

关键文件：

- `RealTimePlotter.h/.cpp`
  - 负责多通道实时/历史曲线绘制、范围控制、缓存裁剪。
- `CScanWidget.h/.cpp`
  - 负责 C 扫图像绘制、历史窗口显示、颜色映射与图像刷新。

修改提示：

- 如果需求涉及“怎么画、怎么刷新、怎么显示区间”，优先看这里
- 如果需求涉及“什么时候切换显示策略”，通常要同时看 `controllers/`

---

### 3.6 `serial/`

职责：

- 串口扫描
- 串口配置
- 串口连接与停止
- 设备控制命令发送
- 原始数据接收与解析接入

关键文件：

- `SerialController.h/.cpp`
  - 串口主控制器，负责端口管理、连接控制、控制命令协作，以及启动后首帧数据超时保护。
- `SerialDataReceiver.h/.cpp`
  - 负责串口数据接收与解析进入上层处理链。
- `TcpDataReceiver.h/.cpp`
  - 负责 TCP 数据接收与解析进入上层处理链。
- `SerialConfig.h`
  - 串口配置结构定义。
- `ConnectionConfig.h`
  - 连接配置结构定义，用于抽象连接方式相关参数。
- `AbstractDataReceiver.h`
  - 数据接收抽象接口。

修改提示：

- 如果需求涉及串口协议、连接、控制命令，优先看这里
- 控制器不应重新耦合具体 UI 控件

---

### 3.7 `style/`

职责：

- 应用整体样式初始化与样式统一

关键文件：
