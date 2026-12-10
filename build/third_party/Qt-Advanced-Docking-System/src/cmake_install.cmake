# Install script for directory: /home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xheadersx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/qtadvanceddocking-qt5" TYPE FILE FILES
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/linux/FloatingWidgetTitleBar.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/ads_globals.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockAreaTabBar.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockAreaTitleBar.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockAreaTitleBar_p.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockAreaWidget.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockContainerWidget.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockManager.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockOverlay.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockSplitter.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockWidget.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockWidgetTab.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockingStateReader.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockFocusController.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/ElidingLabel.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/FloatingDockContainer.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/FloatingDragPreview.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/IconProvider.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/DockComponentsFactory.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/AutoHideSideBar.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/AutoHideTab.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/AutoHideDockContainer.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/PushButton.h"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/ResizeHandle.h"
    "/home/robot/EtherCATapp_v3/build/third_party/Qt-Advanced-Docking-System/src/ads_version.h"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xlicensex" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/ads/license" TYPE FILE FILES
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/../LICENSE"
    "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/../gnu-lgpl-v2.1.md"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "/home/robot/EtherCATapp_v3/build/x64/lib/libqtadvanceddocking-qt5_static.a")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5/adsTargets.cmake")
    file(DIFFERENT EXPORT_FILE_CHANGED FILES
         "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5/adsTargets.cmake"
         "/home/robot/EtherCATapp_v3/build/third_party/Qt-Advanced-Docking-System/src/CMakeFiles/Export/lib/cmake/qtadvanceddocking-qt5/adsTargets.cmake")
    if(EXPORT_FILE_CHANGED)
      file(GLOB OLD_CONFIG_FILES "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5/adsTargets-*.cmake")
      if(OLD_CONFIG_FILES)
        message(STATUS "Old export file \"$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5/adsTargets.cmake\" will be replaced.  Removing files [${OLD_CONFIG_FILES}].")
        file(REMOVE ${OLD_CONFIG_FILES})
      endif()
    endif()
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5" TYPE FILE FILES "/home/robot/EtherCATapp_v3/build/third_party/Qt-Advanced-Docking-System/src/CMakeFiles/Export/lib/cmake/qtadvanceddocking-qt5/adsTargets.cmake")
  if("${CMAKE_INSTALL_CONFIG_NAME}" MATCHES "^()$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5" TYPE FILE FILES "/home/robot/EtherCATapp_v3/build/third_party/Qt-Advanced-Docking-System/src/CMakeFiles/Export/lib/cmake/qtadvanceddocking-qt5/adsTargets-noconfig.cmake")
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5" TYPE FILE RENAME "qtadvanceddocking-qt5Config.cmake" FILES "/home/robot/EtherCATapp_v3/third_party/Qt-Advanced-Docking-System/src/qtadvanceddockingConfig.cmake")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/qtadvanceddocking-qt5" TYPE FILE FILES "/home/robot/EtherCATapp_v3/build/third_party/Qt-Advanced-Docking-System/src/qtadvanceddocking-qt5ConfigVersion.cmake")
endif()

