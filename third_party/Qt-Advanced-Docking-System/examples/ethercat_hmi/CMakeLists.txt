cmake_minimum_required(VERSION 3.16)
project(ads_example_ethercat_hmi VERSION ${QtADS_VERSION})

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} 5.9 COMPONENTS Core Gui Widgets REQUIRED)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

add_executable(EtherCatHmiExample WIN32
    ethercat_hmi.qrc
    main.cpp
    MainWindow.cpp
    MainWindow.h
    docking/DockWorkspace.cpp
    docking/DockWorkspace.h
    ribbon/RibbonBar.cpp
    ribbon/RibbonBar.h
    ribbon/RibbonGroup.cpp
    ribbon/RibbonGroup.h
    ribbon/EtherCatRibbonSetup.cpp
    ribbon/EtherCatRibbonSetup.h
)

target_include_directories(EtherCatHmiExample PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../src"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(EtherCatHmiExample PRIVATE ads::qtadvanceddocking)
target_link_libraries(EtherCatHmiExample PUBLIC
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
)

set_target_properties(EtherCatHmiExample PROPERTIES
    AUTOMOC ON
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    VERSION ${QtADS_VERSION}
    EXPORT_NAME "Qt ADS EtherCAT HMI Example"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${ads_PlatformDir}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${ads_PlatformDir}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${ads_PlatformDir}/bin"
)
