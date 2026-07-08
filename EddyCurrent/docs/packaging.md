# 一键打包说明

项目已提供 Windows 一键打包脚本：

- `scripts/package_release.bat`

该脚本会自动完成以下步骤：

1. 生成 `Release` 构建目录
2. 编译程序
3. 执行 `cmake --install`，收集 Qt 运行库
4. 使用 `CPack + NSIS` 生成安装包
5. 将结果统一输出到 `dist/<版本号>/` 下

## 输出目录

执行完成后会得到：

- `dist/<版本号>/app/`：可直接运行的完整应用目录
- `dist/<版本号>/installer/`：安装包输出目录

示例：

```bat
dist\0.1\app
dist\0.1\installer
```

## 使用方法

在项目根目录执行：

```bat
scripts\package_release.bat
```

如果要指定新版本号：

```bat
scripts\package_release.bat 0.2.0
```

这样会把本次打包结果输出到：

```bat
dist\0.2.0\app
dist\0.2.0\installer
```

如果要自定义安装包显示的软件名称：

```bat
scripts\package_release.bat 0.2.0 "我的检测平台"
```

如果还想同时自定义生成的可执行文件名：

```bat
scripts\package_release.bat 0.2.0 "我的检测平台" myApp
```

如果还要把“制作者/团队名称”写入安装包厂商信息和 exe 元数据：

```bat
scripts\package_release.bat 0.2.0 "我的检测平台" myApp "Your Studio"
```

参数说明：

1. 第 1 个参数：版本号
2. 第 2 个参数：软件显示名称（安装包名称、安装目录名称、桌面快捷方式名称）
3. 第 3 个参数：可执行文件名（生成的 exe 名称）
4. 第 4 个参数：制作者/团队名称（写入安装包 vendor 与 exe 文件属性中的 CompanyName）

## 作者信息写入位置

为满足“放在相对低调位置”的需求，脚本会把第 4 个参数写入到以下位置：

- 安装包元数据：`CPACK_PACKAGE_VENDOR`
- Windows 可执行文件版本信息：`CompanyName`

这类信息通常不会直接显示在主界面，但可在 exe 文件"属性 -> 详细信息"中查看。

## 版本号机制

版本号由打包脚本的第一个参数传入，通过 CMake 编译定义注入到 C++ 代码中，最终同时体现在以下三个位置：

### 版本号流转路径

```
scripts\package_release.bat 1.2.3
        │
        ▼  -DAPP_VERSION="1.2.3"
    CMakeLists.txt
        │
        ├─► project(drawLine VERSION 1.2.3)        → 拆分为 PROJECT_VERSION_MAJOR / MINOR / PATCH
        │
        ├─► target_compile_definitions(... APP_VERSION_STRING="1.2.3")
        │       │
        │       ▼  C++ 宏
        │   main.cpp / mainwindow.cpp
        │       │
        │       ▼  窗口标题
        │   "钢材损伤在线检测系统 - NDT Dashboard v1.2.3"
        │
        ├─► configure_file(appicon.rc ...)          → FILEVERSION / ProductVersion
        │       │
        │       ▼  exe 文件属性
        │   "属性 → 详细信息 → 文件版本 / 产品版本"
        │
        └─► CPACK_PACKAGE_FILE_NAME                → 安装包文件名
                │
                ▼
            "涡流检测平台-1.2.3-win64.exe"
```

### 各位置说明

| 位置 | 写入内容 | 来源 |
|------|----------|------|
| 窗口标题栏 | `钢材损伤在线检测系统 - NDT Dashboard v1.2.3` | `APP_VERSION_STRING` 宏，通过 `mainwindow.cpp` 拼接 |
| exe 文件属性 → 文件版本 | `1.2.3.0` | `FILEVERSION`，由 `PROJECT_VERSION_*` 拆分 |
| exe 文件属性 → 产品版本 | `1.2.3` | `ProductVersion`，由 `APP_VERSION` 直接写入 |
| 安装包文件名 | `涡流检测平台-1.2.3-win64.exe` | `CPACK_PACKAGE_FILE_NAME`，拼接 `PROJECT_VERSION` |

### 版本号格式

支持 `主版本号.次版本号` 或 `主版本号.次版本号.修订号` 两种格式：

```bat
scripts\package_release.bat 0.2           :: 窗口显示 v0.2，exe 文件版本 0.2.0.0
scripts\package_release.bat 1.0.3         :: 窗口显示 v1.0.3，exe 文件版本 1.0.3.0
```

如果未指定版本号，脚本使用默认值 `0.1`。

### 快速发版检查清单

1. 确认版本号已更新（传入脚本第一个参数）
2. 执行打包脚本
3. 检查生成的安装包文件名包含正确版本号
4. 运行程序，确认标题栏显示正确的 `v版本号`
5. 右键 exe → 属性 → 详细信息，确认"文件版本"和"产品版本"正确

## 依赖要求

脚本默认优先从你当前工程已有的 `build/CMakeCache.txt` 中读取以下工具路径：

- Qt CMake
- CPack
- Ninja
- MinGW
- Qt 安装目录

因此建议你至少先在 Qt Creator 中成功配置/编译过一次该项目。

另外还要求本机安装：

- NSIS（需要 `makensis.exe`）

## 当前项目环境路径记录

根据你这次实际打包成功时的环境，当前项目可用路径如下，后续如果换机器或升级 Qt，可优先更新这里：

### 1. CMake / CPack / Ninja

- CMake：`D:\tools\QT\Tools\CMake_64\bin\cmake.exe`
- CPack：`D:\tools\QT\Tools\CMake_64\bin\cpack.exe`
- Ninja：`D:\tools\QT\Tools\Ninja\ninja.exe`

### 2. Qt 运行环境

- Qt Prefix Path：`D:\tools\QT\6.11.0\mingw_64`
- `windeployqt.exe`：`D:\tools\QT\6.11.0\mingw_64\bin\windeployqt.exe`
- `qtpaths6.exe`：`D:\tools\QT\6.11.0\mingw_64\bin\qtpaths6.exe`

### 3. MinGW 工具链

- MinGW Root：`D:\tools\QT\Tools\mingw1310_64`
- GCC：`D:\tools\QT\Tools\mingw1310_64\bin\gcc.exe`
- G++：`D:\tools\QT\Tools\mingw1310_64\bin\g++.exe`

### 4. NSIS

- `makensis.exe`：`D:\tools\NSIS\Bin\makensis.exe`

### 5. Git

- Git 安装目录：`D:\tools\Git`
- 可执行文件可优先使用：
  - `D:\tools\Git\bin\git.exe`
  - `D:\tools\Git\cmd\git.exe`

> 说明：当前 `scripts/package_release.bat` 还没有直接调用 Git；这里记录该路径，主要用于后续如果要补充基于 commit / tag 的版本生成、构建信息写入或发布流程扩展时，可直接复用。

## 当前构建与产物路径记录

本次 `0.1.0` 版本打包过程中，实际使用/生成的目录如下：

- 项目根目录：`D:\Projects\QT6\drawLine`
- 打包构建目录：`D:\Projects\QT6\drawLine\build\package-release`
- 应用安装目录：`D:\Projects\QT6\drawLine\dist\0.1.0\app`
- 安装包汇总目录：`D:\Projects\QT6\drawLine\dist\0.1.0`
- 安装包输出目录：`D:\Projects\QT6\drawLine\dist\0.1.0\installer`

本次生成的 NSIS 安装包文件为：

- `D:\Projects\QT6\drawLine\build\package-release\package\涡流检测平台-0.1.0-win64.exe`

> 说明：`CPack` 原始生成的 `.exe` 安装包位于 `build\package-release\package\` 下；脚本现已增加自动复制步骤，会把生成好的安装包同步复制到 `dist\<版本号>\installer\` 目录，便于归档和分发。

为避免 `CMakeLists.txt` 中固定写死输出目录导致脚本参数失效，当前项目也已调整为：

- 如果脚本传入 `CPACK_PACKAGE_DIRECTORY`，则优先使用脚本指定目录
- 如果没有传入，则回退到默认目录：`build\package-release\package\`

因此现在执行脚本后，安装包应直接落到：

- `dist\<版本号>\installer\`

脚本当前会尝试以下位置：

- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe`
- `D:\tools\NSIS\Bin\makensis.exe`
- `D:\tools\QT\Tools\NSIS\makensis.exe`
- `C:\Program Files (x86)\NSIS\makensis.exe`
- `C:\Program Files\NSIS\makensis.exe`

当前项目已记录但脚本尚未直接使用的工具路径：

- `D:\tools\Git`

另外，脚本会优先读取旧 `build/CMakeCache.txt` 中的工具链信息；如果缓存里的编译器路径失效，现在会自动回退到脚本内置的 Qt/MinGW 默认路径，避免继续使用错误的旧路径。

同时脚本会同时尝试从以下缓存项识别 MinGW：

- `CMAKE_CXX_COMPILER`
- `CMAKE_C_COMPILER`

这可以兼容 Qt Creator 中部分仅明确显示/写入 `gcc.exe` 路径的配置场景。

如果工程路径包含中文或其他非 ASCII 字符，脚本会在打包期间自动使用 `subst` 创建一个临时 ASCII 盘符作为工作路径，避免 Qt `moc` 在生成自动代码时因路径编码报 `Invalid argument`。打包完成或失败退出时会自动释放该临时盘符，最终产物仍输出到原工程的 `dist\<版本号>\` 目录。

如果你的安装位置不同，可直接修改脚本中的路径。

## 版本迭代建议

后续每次发版只需要：

1. 修改版本号参数
2. 执行脚本

例如：

```bat
scripts\package_release.bat 0.3.1
```

这样可以把不同版本的输出按目录隔离，方便归档和回滚。
