@chcp 65001 > nul
@echo off
setlocal EnableExtensions EnableDelayedExpansion

REM 一键打包脚本：Release 构建 + 安装目录 + NSIS 安装包统一输出

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "PROJECT_ROOT=%%~fI"

set "APP_NAME=drawLine"
set "APP_DISPLAY_NAME=涡流检测平台"
set "APP_VERSION=0.1"
set "APP_AUTHOR=drawLine"
if not "%~1"=="" set "APP_VERSION=%~1"
if not "%~2"=="" set "APP_DISPLAY_NAME=%~2"
if not "%~3"=="" set "APP_NAME=%~3"
if not "%~4"=="" set "APP_AUTHOR=%~4"

set "BUILD_DIR=%PROJECT_ROOT%\build\package-release"
set "INSTALL_DIR=%PROJECT_ROOT%\dist\%APP_VERSION%\app"
set "PACKAGE_DIR=%PROJECT_ROOT%\dist\%APP_VERSION%\installer"
set "ARTIFACT_DIR=%PROJECT_ROOT%\dist\%APP_VERSION%"
set "WORK_PROJECT_ROOT=%PROJECT_ROOT%"
set "WORK_BUILD_DIR="
set "WORK_INSTALL_DIR="
set "WORK_PACKAGE_DIR="
set "WORK_ARTIFACT_DIR="
set "WORKSPACE_ALIAS_DRIVE="
set "EXIT_CODE=0"

call :find_cmake_tools
if errorlevel 1 set "EXIT_CODE=1" & goto :cleanup_and_exit

call :find_qt_prefix
if errorlevel 1 set "EXIT_CODE=1" & goto :cleanup_and_exit

call :find_mingw
if errorlevel 1 set "EXIT_CODE=1" & goto :cleanup_and_exit

call :find_makensis
if errorlevel 1 set "EXIT_CODE=1" & goto :cleanup_and_exit

call :prepare_workspace_alias
if errorlevel 1 set "EXIT_CODE=1" & goto :cleanup_and_exit

set "WORK_BUILD_DIR=%WORK_PROJECT_ROOT%\build\package-release"
set "WORK_INSTALL_DIR=%WORK_PROJECT_ROOT%\dist\%APP_VERSION%\app"
set "WORK_PACKAGE_DIR=%WORK_PROJECT_ROOT%\dist\%APP_VERSION%\installer"
set "WORK_ARTIFACT_DIR=%WORK_PROJECT_ROOT%\dist\%APP_VERSION%"

if not exist "%WORK_PROJECT_ROOT%\dist" mkdir "%WORK_PROJECT_ROOT%\dist"

echo.
echo [1/5] 清理旧输出目录...
if exist "%WORK_BUILD_DIR%" rmdir /s /q "%WORK_BUILD_DIR%"
if exist "%WORK_INSTALL_DIR%" rmdir /s /q "%WORK_INSTALL_DIR%"
if exist "%WORK_PACKAGE_DIR%" rmdir /s /q "%WORK_PACKAGE_DIR%"

echo.
echo [2/5] 配置 CMake...
"%CMAKE_EXE%" -S "%WORK_PROJECT_ROOT%" -B "%WORK_BUILD_DIR%" -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH="%QT_PREFIX_PATH%" ^
  -DCMAKE_INSTALL_PREFIX="%WORK_INSTALL_DIR%" ^
  -DCMAKE_MAKE_PROGRAM="%NINJA_EXE%" ^
  -DCMAKE_C_COMPILER="%MINGW_ROOT%\bin\gcc.exe" ^
  -DCMAKE_CXX_COMPILER="%MINGW_ROOT%\bin\g++.exe" ^
  -DAPP_EXECUTABLE_NAME="%APP_NAME%" ^
  -DAPP_DISPLAY_NAME="%APP_DISPLAY_NAME%" ^
  -DAPP_AUTHOR_NAME="%APP_AUTHOR%" ^
  -DAPP_VERSION="%APP_VERSION%" ^
  -DCPACK_PACKAGE_DIRECTORY="%WORK_PACKAGE_DIR%"
if errorlevel 1 goto :fail

echo.
echo [3/5] 编译 Release...
"%CMAKE_EXE%" --build "%WORK_BUILD_DIR%" --config Release
if errorlevel 1 goto :fail

echo.
echo [4/5] 安装并收集运行库...
"%CMAKE_EXE%" --install "%WORK_BUILD_DIR%" --config Release
if errorlevel 1 goto :fail

echo.
echo [5/5] 生成安装包...
set "PATH=%NSIS_DIR%;%PATH%"
"%CPACK_EXE%" --config "%WORK_BUILD_DIR%\CPackConfig.cmake" -C Release
if errorlevel 1 goto :fail

call :collect_installer
if errorlevel 1 goto :fail

echo.
echo 打包完成。
echo APP DIR: %INSTALL_DIR%
echo INSTALLER DIR: %PACKAGE_DIR%
echo ARTIFACT DIR: %ARTIFACT_DIR%
goto :cleanup_and_exit

:collect_installer
if not exist "%WORK_PACKAGE_DIR%" mkdir "%WORK_PACKAGE_DIR%"
set "GENERATED_INSTALLER="
for %%I in ("%WORK_PACKAGE_DIR%\*.exe") do set "GENERATED_INSTALLER=%%~fI"
if not defined GENERATED_INSTALLER (
  for %%I in ("%WORK_BUILD_DIR%\package\*.exe") do set "GENERATED_INSTALLER=%%~fI"
)
if not defined GENERATED_INSTALLER (
  echo 未找到生成的安装包 exe，已检查：
  echo   1. %PACKAGE_DIR%
  echo   2. %BUILD_DIR%\package
  exit /b 1
)
for %%I in ("%GENERATED_INSTALLER%") do set "GENERATED_INSTALLER_NAME=%%~nxI"
if exist "%PACKAGE_DIR%\%GENERATED_INSTALLER_NAME%" goto :installer_collected
if /I not "%GENERATED_INSTALLER%"=="%WORK_PACKAGE_DIR%\%GENERATED_INSTALLER_NAME%" (
  copy /y "%GENERATED_INSTALLER%" "%WORK_PACKAGE_DIR%\" > nul
  if errorlevel 1 (
    echo 安装包复制到 %PACKAGE_DIR% 失败。
    exit /b 1
  )
)
:installer_collected
echo 已生成安装包: %PACKAGE_DIR%\%GENERATED_INSTALLER_NAME%
exit /b 0

:prepare_workspace_alias
set "AVAILABLE_DRIVE_LETTER="
for %%L in (Z Y X W V U T S R Q P O N M L K J I H G F E D) do (
  if not exist "%%L:\" if not defined AVAILABLE_DRIVE_LETTER set "AVAILABLE_DRIVE_LETTER=%%L"
)
if not defined AVAILABLE_DRIVE_LETTER (
  echo 未找到可用的临时盘符，无法为打包创建 ASCII 工作路径。
  exit /b 1
)

subst %AVAILABLE_DRIVE_LETTER%: "%PROJECT_ROOT%" > nul
if errorlevel 1 (
  echo 创建临时盘符失败，无法为打包创建 ASCII 工作路径。
  exit /b 1
)

set "WORKSPACE_ALIAS_DRIVE=%AVAILABLE_DRIVE_LETTER%:"
set "WORK_PROJECT_ROOT=%WORKSPACE_ALIAS_DRIVE%\."
echo 使用临时工作路径: %WORK_PROJECT_ROOT%
exit /b 0

:cleanup_workspace_alias
if defined WORKSPACE_ALIAS_DRIVE subst %WORKSPACE_ALIAS_DRIVE% /d > nul
set "WORKSPACE_ALIAS_DRIVE="
exit /b 0

:find_cmake_tools
set "CMAKE_EXE="
set "CPACK_EXE="
set "NINJA_EXE="

if exist "%PROJECT_ROOT%\build\CMakeCache.txt" (
  for /f "tokens=1,* delims==" %%A in ('findstr /b /c:"CMAKE_CPACK_COMMAND:INTERNAL=" "%PROJECT_ROOT%\build\CMakeCache.txt"') do set "CPACK_EXE=%%B"
  for /f "tokens=1,* delims==" %%A in ('findstr /b /c:"CMAKE_MAKE_PROGRAM:STRING=" "%PROJECT_ROOT%\build\CMakeCache.txt"') do set "NINJA_EXE=%%B"
)

if defined CPACK_EXE (
  for %%I in ("%CPACK_EXE%") do set "CMAKE_BIN_DIR=%%~dpI"
  if exist "%CMAKE_BIN_DIR%cmake.exe" set "CMAKE_EXE=%CMAKE_BIN_DIR%cmake.exe"
)

if defined CPACK_EXE if not exist "%CPACK_EXE%" set "CPACK_EXE="
if defined NINJA_EXE if not exist "%NINJA_EXE%" set "NINJA_EXE="
if defined CMAKE_EXE if not exist "%CMAKE_EXE%" set "CMAKE_EXE="

if not defined CMAKE_EXE if exist "D:\tools\QT\Tools\CMake_64\bin\cmake.exe" set "CMAKE_EXE=D:\tools\QT\Tools\CMake_64\bin\cmake.exe"
if not defined CPACK_EXE if exist "D:\tools\QT\Tools\CMake_64\bin\cpack.exe" set "CPACK_EXE=D:\tools\QT\Tools\CMake_64\bin\cpack.exe"
if not defined NINJA_EXE if exist "D:\tools\QT\Tools\Ninja\ninja.exe" set "NINJA_EXE=D:\tools\QT\Tools\Ninja\ninja.exe"

if not defined CMAKE_EXE (
  echo 未找到 cmake.exe，请先安装 Qt/CMake，或修改脚本中的路径。
  exit /b 1
)
if not defined CPACK_EXE (
  echo 未找到 cpack.exe，请先安装 Qt/CMake，或修改脚本中的路径。
  exit /b 1
)
if not defined NINJA_EXE (
  echo 未找到 ninja.exe，请先安装 Qt/Ninja，或修改脚本中的路径。
  exit /b 1
)
exit /b 0

:find_qt_prefix
set "QT_PREFIX_PATH="
if exist "%PROJECT_ROOT%\build\CMakeCache.txt" (
  for /f "tokens=1,* delims==" %%A in ('findstr /b /c:"CMAKE_PREFIX_PATH:STRING=" "%PROJECT_ROOT%\build\CMakeCache.txt"') do set "QT_PREFIX_PATH=%%B"
)
if not defined QT_PREFIX_PATH if exist "D:\tools\QT\6.11.0\mingw_64" set "QT_PREFIX_PATH=D:\tools\QT\6.11.0\mingw_64"
if not defined QT_PREFIX_PATH (
  echo 未找到 Qt 安装目录，请先用 Qt Creator 成功配置一次工程，或修改脚本中的 QT_PREFIX_PATH。
  exit /b 1
)
exit /b 0

:find_mingw
set "MINGW_ROOT="
set "CXX_COMPILER="
set "C_COMPILER="
set "MINGW_BIN="
if exist "%PROJECT_ROOT%\build\CMakeCache.txt" (
  for /f "tokens=1,* delims==" %%A in ('findstr /b /c:"CMAKE_CXX_COMPILER:FILEPATH=" "%PROJECT_ROOT%\build\CMakeCache.txt"') do set "CXX_COMPILER=%%B"
  for /f "tokens=1,* delims==" %%A in ('findstr /b /c:"CMAKE_C_COMPILER:FILEPATH=" "%PROJECT_ROOT%\build\CMakeCache.txt"') do set "C_COMPILER=%%B"
)
if defined CXX_COMPILER if not exist "%CXX_COMPILER%" set "CXX_COMPILER="
if defined C_COMPILER if not exist "%C_COMPILER%" set "C_COMPILER="
if defined CXX_COMPILER (
  for %%I in ("%CXX_COMPILER%") do set "MINGW_BIN=%%~dpI"
)
if not defined MINGW_BIN if defined C_COMPILER (
  for %%I in ("%C_COMPILER%") do set "MINGW_BIN=%%~dpI"
)
if defined MINGW_BIN (
  for %%I in ("%MINGW_BIN%..") do set "MINGW_ROOT=%%~fI"
)
if not defined MINGW_ROOT if exist "D:\tools\QT\Tools\mingw1310_64\bin\g++.exe" set "MINGW_ROOT=D:\tools\QT\Tools\mingw1310_64"
if not defined MINGW_ROOT if exist "D:\tools\QT\Tools\mingw1310_64\bin\gcc.exe" set "MINGW_ROOT=D:\tools\QT\Tools\mingw1310_64"
if not defined MINGW_ROOT (
  echo 未找到 MinGW 编译器，请先安装 Qt MinGW 工具链，或修改脚本中的 MINGW_ROOT。
  exit /b 1
)
if not exist "%MINGW_ROOT%\bin\g++.exe" (
  echo MinGW 路径无效：%MINGW_ROOT%\bin\g++.exe
  if exist "%MINGW_ROOT%\bin\gcc.exe" echo 已检测到 gcc.exe，但未检测到 g++.exe，请确认是否安装了完整的 MinGW C++ 工具链。
  exit /b 1
)
exit /b 0

:find_makensis
set "NSIS_DIR="
if exist "D:\tools\NSIS\Bin\makensis.exe" set "NSIS_DIR=D:\tools\NSIS\Bin"
if exist "D:\tools\QT\Tools\NSIS\makensis.exe" set "NSIS_DIR=D:\tools\QT\Tools\NSIS"
if not defined NSIS_DIR if exist "C:\Program Files (x86)\NSIS\makensis.exe" set "NSIS_DIR=C:\Program Files (x86)\NSIS"
if not defined NSIS_DIR if exist "C:\Program Files\NSIS\makensis.exe" set "NSIS_DIR=C:\Program Files\NSIS"
if not defined NSIS_DIR (
  echo 未找到 makensis.exe。请安装 NSIS，或把它加入 PATH 后再执行。
  exit /b 1
)
exit /b 0

:fail
echo.
echo 打包失败，请根据上方日志检查原因。
set "EXIT_CODE=1"
goto :cleanup_and_exit

:cleanup_and_exit
call :cleanup_workspace_alias
exit /b %EXIT_CODE%
