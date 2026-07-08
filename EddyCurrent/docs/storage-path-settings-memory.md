# 存储路径设置记忆文档

> 使用本文件前，优先阅读：`docs/project-maintenance-guide.md`
>
> 原因：`project-maintenance-guide.md` 负责项目整体结构、目录职责、文件职责、构建环境与 AI 协作规则；`docs/project-feature-map.md` 负责功能定位；本文档仅聚焦"存储路径设置"这一条复杂功能链路，供后续维护、排障、扩展时按需建立局部上下文。
>
> 当前定位补充：本文档是**按需阅读的专题文档**，不是所有任务的默认必读项。只有当任务涉及设置页、路径持久化、导出目录、目录校验、采集文件重绑定等主题时，再深入阅读本文档。

---

## 1. 文档目的

本文档用于记录当前项目中"CSV 数据目录 / 图像导出目录 / 启动功能开关"的设计现状、代码职责分配、运行流程与维护注意事项，避免后续 AI 或开发者在不了解全链路的情况下，重复做出与当前架构不一致的修改。

当前实现目标不是"把路径写死在程序目录"，而是：

- 允许用户配置 CSV 数据目录与图像保存目录
- 使用 `QSettings` 持久化保存路径
- 允许用户配置"启动时开启自适应窗口""启动时开启自动校准"
- 在启动、采集、导出等关键节点执行目录校验
- 当路径失效或不可写时，引导用户进入设置页修复
- 保证实时采集文件、导出 CSV、导出图像都统一走同一套路径配置来源

---

## 2. 当前设计结论

### 2.1 路径配置来源

统一由 `data/StoragePathManager.{h,cpp}` 管理。

它负责：

- 提供默认 CSV 目录
- 提供默认图像目录
- 从 `QSettings` 读取已保存路径
- 将用户设置写回 `QSettings`
- 校验目录是否存在，不存在时自动创建

### 2.2 持久化键

当前 `QSettings` 使用以下键：

- `storage/csvDirectory`
- `storage/imageDirectory`
- `startup/adaptiveWindowEnabled`
- `startup/autoCalibrationEnabled`

### 2.3 默认目录策略

默认根目录来自：

- `QStandardPaths::AppDataLocation`

在此根目录下再拆分为：

- `captures`：CSV 数据目录
- `images`：图像保存目录

如果 `QStandardPaths::AppDataLocation` 为空，则回退到：

- `当前工作目录/drawLineData`

再在其下创建：

- `drawLineData/captures`
- `drawLineData/images`

### 2.4 配置生效范围

当前配置会影响以下功能：

- 实时采集 CSV 文件创建位置
- 可见区间 CSV 导出位置
- 曲线图 PNG 导出位置
- C 扫图像 PNG 导出位置
- 数据加载页打开文件对话框时的默认起始目录
- 软件启动后功能列表页中"自适应窗口""自动校准"的默认开关状态
- 点击采集后，自适应窗口与自动校准控制器的初始生效状态

---

## 3. 当前关键代码与职责

### 3.1 `data/StoragePathManager.h/.cpp`

这是路径配置的唯一基础设施层。

#### 核心接口

- `defaultCsvDirectory()`：返回默认 CSV 目录
- `defaultImageDirectory()`：返回默认图像目录
- `csvDirectory()`：返回当前生效的 CSV 目录
- `imageDirectory()`：返回当前生效的图像目录
- `setCsvDirectory(const QString &path)`：保存 CSV 目录
- `setImageDirectory(const QString &path)`：保存图像目录
- `ensureCsvDirectory()`：校验/创建 CSV 目录
- `ensureImageDirectory()`：校验/创建图像目录
- `ensureAllDirectories()`：同时校验 CSV 与图像目录

#### 当前实现特点

- 使用 `QDir(path).absolutePath()` 统一绝对路径
- 使用 `QDir::fromNativeSeparators(...)` 统一分隔符格式
- 若路径不存在则使用 `QDir().mkpath(...)` 自动创建
- 若目标存在但不是目录，返回错误信息

#### 维护约束

后续如果新增任何"依赖存储路径"的功能，不应自己拼目录、自己读 `QSettings`，而应统一接入 `StoragePathManager`。

---

### 3.2 `controllers/StorageSettingsController.h/.cpp`

这是"设置页存储路径业务控制器"。

它不负责 UI 展示，而负责：

- 向 UI 提供当前路径
- 保存用户输入的新路径
- 校验目录是否合法
- 在路径保存后，协调 `SessionDataStore` 重新绑定当前采集文件

#### 关键逻辑

##### `validateStoragePaths()`

逻辑分两层：

1. 先调用 `StoragePathManager::ensureAllDirectories()`
2. 如果目录可用，但 `SessionDataStore` 当前还没有绑定采集文件，则调用 `rebindSessionFile()` 创建新的采集文件

这意味着当前系统不仅校验"目录存在"，也校验"采集链路是否还能在当前目录下正常落文件"。

---

### 3.3 `controllers/SettingsCoordinator.h/.cpp`

这是"设置页 UI 协调器"。

它负责：

- 协调 `SettingsPanel`（UI 层）与 `StorageSettingsController`（业务层）之间的交互
- 向 UI 提供当前已保存的路径与启动功能开关状态
- 处理目录浏览对话框的打开逻辑
- 保存用户输入的新路径并校验合法性
- 跟踪"用户已编辑但尚未保存"的状态

#### 关键接口

- `applyStoredPathsToUi()`：将已保存的路径与启动功能开关回填到 UI
- `validateStoragePaths()`：校验当前存储路径是否可用
- `openCsvDirectoryDialog()`：打开 CSV 目录选择对话框
- `openImageDirectoryDialog()`：打开图像目录选择对话框
- `savePaths()`：保存路径并协调采集文件重绑定
- `hasUnsavedChanges()`：检查是否有未保存的变更
- `discardUnsavedChanges()`：丢弃未保存的变更，恢复到上次保存状态

#### 信号

- `pathsSaved(csvPath, imagePath, sessionFilePath)`：路径保存成功后发出
- `unsavedChangesChanged(hasUnsavedChanges)`：未保存状态变化时发出

---

### 3.4 `ui/SettingsPanel.h/.cpp`

这是"设置页 UI 面板"。

它负责：

- 展示 CSV 目录与图像目录的输入框
- 提供目录浏览按钮
- 展示启动功能开关（自适应窗口、自动校准、滤波器）
- 提供保存按钮
- 显示操作结果通知

#### 关键接口

- `setPaths(csvPath, imagePath)`：设置路径输入框的值
- `setStartupOptions(adaptiveEnabled, autoCalibrationEnabled, filterEnabled)`：设置启动功能开关状态
- `csvPath()` / `imagePath()`：获取当前输入框中的路径值
- `startupAdaptiveWindowEnabled()` / `startupAutoCalibrationEnabled()` / `startupFilterEnabled()`：获取启动功能开关状态
- `setNotice(message, isError)`：显示操作结果通知
- `clearNotice()`：清除通知

#### 信号

- `browseCsvRequested()`：用户点击 CSV 目录浏览按钮
- `browseImageRequested()`：用户点击图像目录浏览按钮
- `pathsEdited()`：用户编辑了路径输入框
- `saveRequested(csvPath, imagePath)`：用户点击保存按钮

---

## 4. 完整调用链路

### 4.1 路径保存流程

```
用户点击"保存"按钮
    ↓
SettingsPanel::saveRequested(csvPath, imagePath)
    ↓
SettingsCoordinator::savePaths()
    ↓
StorageSettingsController::saveAndValidatePaths()
    ↓
StoragePathManager::setCsvDirectory() / setImageDirectory()
    ↓
StoragePathManager::ensureAllDirectories()
    ↓
SessionDataStore::rebindSessionFile()
    ↓
SettingsCoordinator::pathsSaved(csvPath, imagePath, sessionFilePath)
    ↓
MainWindow 更新状态栏消息
```

### 4.2 目录浏览流程

```
用户点击"浏览"按钮
    ↓
SettingsPanel::browseCsvRequested() / browseImageRequested()
    ↓
SettingsCoordinator::openCsvDirectoryDialog() / openImageDirectoryDialog()
    ↓
QFileDialog::getExistingDirectory()
    ↓
SettingsPanel::setPaths() 更新输入框
    ↓
SettingsCoordinator::updateDirtyState() 更新未保存状态
```

---

## 5. 常见问题与排障

### 5.1 路径保存后不生效

检查点：

1. 确认 `StoragePathManager::setCsvDirectory()` 是否被调用
2. 确认 `QSettings` 是否正确写入（检查 `storage/csvDirectory` 键）
3. 确认 `SessionDataStore::rebindSessionFile()` 是否成功执行

### 5.2 目录无法创建

可能原因：

1. 路径包含非法字符
2. 父目录不存在且无写入权限
3. 目标路径已存在同名文件（非目录）

### 5.3 启动功能开关不生效

检查点：

1. 确认 `QSettings` 中 `startup/adaptiveWindowEnabled` 等键是否正确写入
2. 确认 `MainWindow::applyStoredStartupFeatureSettings()` 是否在启动时被调用
3. 确认相关控制器是否正确响应开关状态
