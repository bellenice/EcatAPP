cmake_minimum_required(VERSION 3.16)

project(EtCapp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Let uic find forms under ui/ when sources include "ui_Xxx.h".
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/ui)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# Build ADS from the copy shipped with this project.  This keeps the project
# self-contained and avoids requiring a system-wide ADS installation.
set(BUILD_EXAMPLES OFF CACHE BOOL "Do not build ADS examples from EtCapp" FORCE)
set(BUILD_STATIC ON CACHE BOOL "Build ADS as a static library" FORCE)
add_subdirectory(third_party/Qt-Advanced-Docking-System)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    core/gateway_types.h
    core/gateway_client.cpp
    core/gateway_client.h
    core/robot_session.cpp
    core/robot_session.h
    core/project.h
    core/script_runner.cpp
    core/script_runner.h
    core/script_bridge.cpp
    core/script_bridge.h
    editor/codeeditor.cpp
    editor/codeeditor.h
    editor/highlighter.h
    editor/scriptpage.cpp
    editor/scriptpage.h
    widgets/axisparameters.cpp
    widgets/axisparameters.h
    widgets/outputpanel.cpp
    widgets/outputpanel.h
    widgets/toolpage.cpp
    widgets/toolpage.h
    widgets/statuspanel.cpp
    widgets/statuspanel.h
    widgets/connectdialog.cpp
    widgets/connectdialog.h
    widgets/scopewidget.h
    widgets/visualpage.cpp
    widgets/visualpage.h
    widgets/icons.cpp
    widgets/icons.h
    widgets/manualpage.cpp
    widgets/manualpage.h
    widgets/flowcanvas.cpp
    widgets/flowcanvas.h
    widgets/flowmodel.cpp
    widgets/flowmodel.h
    widgets/flowprops.cpp
    widgets/flowprops.h
    widgets/projecttree.cpp
    widgets/projecttree.h
    ui/AxisParameters.ui
    ui/OutputPanel.ui
    ui/ToolPage.ui
    resources/resources.qrc
)

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_executable(EtCapp MANUAL_FINALIZATION ${PROJECT_SOURCES})
else()
    add_executable(EtCapp ${PROJECT_SOURCES})
endif()

target_include_directories(EtCapp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(EtCapp PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
    ads::qtadvanceddocking
)

target_compile_definitions(EtCapp PRIVATE QT_NO_KEYWORDS)

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/python DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

set_target_properties(EtCapp PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS EtCapp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(EtCapp)
endif()
