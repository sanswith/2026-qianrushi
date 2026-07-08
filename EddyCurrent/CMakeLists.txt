cmake_minimum_required(VERSION 3.16)

# 项目名称和版本
set(APP_VERSION "0.1" CACHE STRING "Application version used for build and packaging")
project(drawLine VERSION ${APP_VERSION} LANGUAGES CXX)

set(APP_TARGET_NAME drawLine)
set(APP_EXECUTABLE_NAME "drawLine" CACHE STRING "Executable file name")
set(APP_DISPLAY_NAME "涡流检测平台" CACHE STRING "Application display name used by installer")
set(APP_PACKAGE_VENDOR "drawLine" CACHE STRING "Application vendor used by installer")
set(APP_AUTHOR_NAME "drawLine" CACHE STRING "Author/company name stored in package and executable metadata")

# 自动处理 Qt 的元对象编译 (MOC)、UI 文件编译 (UIC) 和资源文件 (RCC)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt 6 建议使用 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. 查找 Qt 6 核心及功能模块
# qcustomplot 额外依赖 PrintSupport（PDF/打印相关类型在头文件中出现）
find_package(Qt6 COMPONENTS Core Gui Widgets SerialPort Network Svg PrintSupport OpenGL REQUIRED)

option(DRAWLINE_BUILD_MOBILE_SKELETON "Build the experimental Qt Quick mobile shell." OFF)

# 引入 ElaWidgetTools
set(ELA_WIDGET_TOOLS_DIR "${CMAKE_SOURCE_DIR}/ElaWidgetTools")
add_subdirectory(${ELA_WIDGET_TOOLS_DIR} ${CMAKE_BINARY_DIR}/ElaWidgetTools)

set(APP_ICON_ICO "${CMAKE_SOURCE_DIR}/icons/applog.ico")
set(APP_ICON_RC "${CMAKE_SOURCE_DIR}/appicon.rc")
set(APP_ICON_RC_CONFIGURED "${CMAKE_BINARY_DIR}/generated/appicon.rc")

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")

set(APP_VERSION_MAJOR_NUM ${PROJECT_VERSION_MAJOR})
set(APP_VERSION_MINOR_NUM ${PROJECT_VERSION_MINOR})
set(APP_VERSION_PATCH_NUM ${PROJECT_VERSION_PATCH})
set(APP_VERSION_TWEAK_NUM ${PROJECT_VERSION_TWEAK})

if("${APP_VERSION_MAJOR_NUM}" STREQUAL "")
    set(APP_VERSION_MAJOR_NUM 0)
endif()
if("${APP_VERSION_MINOR_NUM}" STREQUAL "")
    set(APP_VERSION_MINOR_NUM 0)
endif()
if("${APP_VERSION_PATCH_NUM}" STREQUAL "")
    set(APP_VERSION_PATCH_NUM 0)
endif()
if("${APP_VERSION_TWEAK_NUM}" STREQUAL "")
    set(APP_VERSION_TWEAK_NUM 0)
endif()

configure_file("${APP_ICON_RC}" "${APP_ICON_RC_CONFIGURED}" @ONLY)

set(DRAWLINE_CORE_SOURCES
    data/FrameRecord.h
    data/FrameProcessingService.h
    data/FrameProcessingService.cpp
    data/FramePreviewSnapshot.h
    data/FramePreviewService.h
    data/FramePreviewService.cpp
    data/FrameHeatmapSnapshot.h
    data/FrameHeatmapService.h
    data/FrameHeatmapService.cpp
    data/TransportTypes.h
    data/TcpFrameStreamDecoder.h
    data/TcpFrameStreamDecoder.cpp
    data/TransportSessionState.h
    data/TransportSessionState.cpp
    data/TransportSessionService.h
    data/TransportSessionService.cpp
    data/LiveTcpCaptureService.h
    data/LiveTcpCaptureService.cpp
    data/LiveSessionRecordingService.h
    data/LiveSessionRecordingService.cpp
    data/RecentSessionCatalogService.h
    data/RecentSessionCatalogService.cpp
    data/ImportedSessionState.h
    data/ImportedSessionState.cpp
    data/ImportedSessionService.h
    data/ImportedSessionService.cpp
    data/ImportedPlaybackService.h
    data/ImportedPlaybackService.cpp
    data/IFrameSource.h
    data/CsvFrameFileReader.h
    data/CsvFrameFileReader.cpp
    data/ImportedSessionData.h
    data/ImportedSessionData.cpp
    data/ChannelModel.h
    data/ChannelModel.cpp
    data/SessionDataStore.h
    data/SessionDataStore.cpp
    data/StoragePathManager.h
    data/StoragePathManager.cpp
    data/SignalFilterProcessor.h
    data/SignalFilterProcessor.cpp
    data/detect_pattern.h
    data/detect_pattern.cpp
)

add_library(drawLineCore STATIC
    ${DRAWLINE_CORE_SOURCES}
)

target_include_directories(drawLineCore PUBLIC
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/data
)

target_link_libraries(drawLineCore PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Network
)

# 2. 创建可执行程序
qt_add_executable(${APP_TARGET_NAME}
    main.cpp
    resources.qrc
    ${APP_ICON_RC_CONFIGURED}

    # ---- style/ — 样式与图标 ----
    style/AppStyle.h
    style/AppStyle.cpp

    # ---- serial/ — 串口通信层 ----
    serial/AbstractDataReceiver.h
    serial/ConnectionConfig.h
    serial/SerialConfig.h
    serial/SerialDataReceiver.h
    serial/SerialDataReceiver.cpp
    serial/TcpDataReceiver.h
    serial/TcpDataReceiver.cpp
    serial/SerialController.h
    serial/SerialController.cpp

    # ---- data/ — 数据模型与持久化 ----
    data/ChannelManager.h
    data/ChannelManager.cpp

    # ---- display/ — 图表与C扫显示 ----
    display/SignalPlotWidget.h
    display/SignalPlotWidget.cpp
    display/RealTimePlotter.h
    display/RealTimePlotter.cpp
    display/CScanWidget.h
    display/CScanWidget.cpp
    qcustomplot/qcustomplot.cpp

    # ---- controllers/ — 业务控制器 ----
    controllers/ViewStateController.h
    controllers/ViewStateController.cpp
    controllers/AcquisitionController.h
    controllers/AcquisitionController.cpp
    controllers/AutoCalibrationController.h
    controllers/AutoCalibrationController.cpp
    controllers/DisplayRangeController.h
    controllers/DisplayRangeController.cpp
    controllers/ImportController.h
    controllers/ImportController.cpp
    controllers/SettingsCoordinator.h
    controllers/SettingsCoordinator.cpp
    controllers/StorageSettingsController.h
    controllers/StorageSettingsController.cpp
    controllers/ExportManager.h
    controllers/ExportManager.cpp

    # ---- ui/ — 界面面板与主窗口 ----
    ui/mainwindow.h
    ui/mainwindow.cpp
    ui/SideNavBar.h
    ui/SideNavBar.cpp
    ui/ConnectionPanel.h
    ui/ConnectionPanel.cpp
    ui/ParameterPanel.h
    ui/ParameterPanel.cpp
    ui/FeatureListPanel.h
    ui/FeatureListPanel.cpp
    ui/DataLoadPanel.h
    ui/DataLoadPanel.cpp
    ui/SettingsPanel.h
    ui/SettingsPanel.cpp
    ui/DisplayPanel.h
    ui/DisplayPanel.cpp
)

# 3. 将各功能子目录加入头文件搜索路径
# 使所有 #include "FileName.h" 在任意子目录中仍可正常解析，无需相对路径前缀
target_include_directories(${APP_TARGET_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/style
    ${CMAKE_SOURCE_DIR}/serial
    ${CMAKE_SOURCE_DIR}/data
    ${CMAKE_SOURCE_DIR}/display
    ${CMAKE_SOURCE_DIR}/controllers
    ${CMAKE_SOURCE_DIR}/ui
)

# 4. 链接功能模块
# 只有在这里链接了，代码中的 #include <QSerialPort> 等才能正常工作
target_link_libraries(${APP_TARGET_NAME} PRIVATE
    drawLineCore
    Qt6::Widgets
    Qt6::SerialPort
    Qt6::Network
    Qt6::Svg
    Qt6::PrintSupport
    Qt6::OpenGL
    opengl32
    ElaWidgetTools
)

if(DRAWLINE_BUILD_MOBILE_SKELETON)
    add_subdirectory(mobile)
endif()

# 5. 将工程源码根目录传给运行时，避免保存路径落到 build 目录
target_compile_definitions(${APP_TARGET_NAME} PRIVATE
    QCUSTOMPLOT_USE_OPENGL
    PROJECT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    APP_AUTHOR_NAME="${APP_AUTHOR_NAME}"
    APP_VERSION_STRING="${APP_VERSION}"
)

# 6. 设置应用图标和版本属性（主要针对 macOS，Windows 下可保留）
set_target_properties(${APP_TARGET_NAME} PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "${APP_EXECUTABLE_NAME}"
)

include(GNUInstallDirs)

install(TARGETS ${APP_TARGET_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(TARGETS ElaWidgetTools
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES ${APP_ICON_ICO}
    DESTINATION ${CMAKE_INSTALL_BINDIR}/icons
)

qt_generate_deploy_app_script(
    TARGET ${APP_TARGET_NAME}
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})

set(CPACK_PACKAGE_NAME "${APP_DISPLAY_NAME}")
set(CPACK_PACKAGE_FILE_NAME "${APP_DISPLAY_NAME}-${PROJECT_VERSION}-win64")
set(CPACK_PACKAGE_VENDOR "${APP_AUTHOR_NAME}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "${APP_DISPLAY_NAME}")
set(CPACK_PACKAGE_EXECUTABLES "${APP_EXECUTABLE_NAME};${APP_DISPLAY_NAME}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/.gitignore")
if(NOT DEFINED CPACK_PACKAGE_DIRECTORY OR CPACK_PACKAGE_DIRECTORY STREQUAL "")
    set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
endif()
cmake_path(CONVERT "${CPACK_PACKAGE_DIRECTORY}" TO_CMAKE_PATH_LIST CPACK_PACKAGE_DIRECTORY)

set(CPACK_NSIS_DISPLAY_NAME "${APP_DISPLAY_NAME}")
set(CPACK_NSIS_PACKAGE_NAME "${APP_DISPLAY_NAME}")
set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/icons/applog.ico")
set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/icons/applog.ico")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\${APP_EXECUTABLE_NAME}.exe")
set(CPACK_NSIS_CREATE_ICONS_EXTRA
    "CreateShortCut '$DESKTOP\\\\${APP_DISPLAY_NAME}.lnk' '$INSTDIR\\\\bin\\\\${APP_EXECUTABLE_NAME}.exe' '' '$INSTDIR\\\\bin\\\\icons\\\\applog.ico'"
)
set(CPACK_NSIS_DELETE_ICONS_EXTRA
    "Delete '$DESKTOP\\\\${APP_DISPLAY_NAME}.lnk'"
)

set(CPACK_SOURCE_GENERATOR "ZIP")

include(CPack)

# 4. 完成可执行程序的最后处理（Qt 6 专用宏）
# qt_finalize_executable(${APP_TARGET_NAME})
