find_package(Qt6 COMPONENTS Qml Quick QuickControls2 QuickDialogs2 REQUIRED)

qt_add_executable(drawLineMobileShell
    main.cpp
    MobileSessionFacade.h
    MobileSessionFacade.cpp
    mobile_resources.qrc
)

target_include_directories(drawLineMobileShell PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/data
)

target_link_libraries(drawLineMobileShell PRIVATE
    drawLineCore
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
)

target_compile_definitions(drawLineMobileShell PRIVATE
    APP_VERSION_STRING="${APP_VERSION}"
)

set_target_properties(drawLineMobileShell PROPERTIES
    OUTPUT_NAME "drawLineMobileShell"
)

if(ANDROID)
    set_property(TARGET drawLineMobileShell APPEND PROPERTY
        QT_ANDROID_PACKAGE_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()
