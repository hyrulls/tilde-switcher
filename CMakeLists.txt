# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)

project(VirtualATEMStudio
    VERSION 1.2.0
    DESCRIPTION "Software-based live production video switcher"
    HOMEPAGE_URL "https://github.com/virtual-atem-studio/virtual-atem-studio"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(VAS_BUILD_TESTS "Build unit tests" ON)
option(VAS_ALLOW_GPL_ENCODERS "Allow the GPL x264 encoder at runtime (affects licence of the distribution)" OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Sql)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED IMPORTED_TARGET
    gstreamer-1.0>=1.20 gstreamer-app-1.0>=1.20 gstreamer-video-1.0>=1.20)

qt_standard_project_setup()

# ---------------------------------------------------------------- engine library
add_library(vascore STATIC
    src/core/Types.h
    src/core/Application.h          src/core/Application.cpp
    src/core/ConfigManager.h        src/core/ConfigManager.cpp
    src/capture/DeviceDiscovery.h   src/capture/DeviceDiscovery.cpp
    src/capture/SourceManager.h     src/capture/SourceManager.cpp
    src/switcher/SwitcherEngine.h   src/switcher/SwitcherEngine.cpp
    src/compositor/Compositor.h     src/compositor/Compositor.cpp
    src/video/FrameHub.h
    src/audio/AudioEngine.h         src/audio/AudioEngine.cpp
    src/recording/OutputSession.h   src/recording/OutputSession.cpp
    src/recording/OutputManager.h   src/recording/OutputManager.cpp
    src/macro/MacroEngine.h         src/macro/MacroEngine.cpp
    src/hardware/HardwareProfiler.h src/hardware/HardwareProfiler.cpp
    src/monitoring/SystemMonitor.h  src/monitoring/SystemMonitor.cpp
    src/virtual_camera/AkVirtualCamera.h src/virtual_camera/AkVirtualCamera.cpp
    src/platform/Platform.h

)
if(WIN32)
    target_sources(vascore PRIVATE src/platform/windows/PlatformWindows.cpp)
else()
    target_sources(vascore PRIVATE src/platform/linux/PlatformLinux.cpp)
endif()
target_include_directories(vascore PUBLIC src)
target_link_libraries(vascore PUBLIC Qt6::Core Qt6::Gui Qt6::Sql Qt6::Quick PkgConfig::GST)
target_compile_definitions(vascore PUBLIC VAS_VERSION="${PROJECT_VERSION}" QT_NO_CAST_FROM_BYTEARRAY)
if(VAS_ALLOW_GPL_ENCODERS)
    target_compile_definitions(vascore PUBLIC VAS_ALLOW_GPL_ENCODERS)
endif()
if(WIN32)
    target_compile_definitions(vascore PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(MSVC)
    target_compile_options(vascore PUBLIC /W3 /permissive- /utf-8)
else()
    target_compile_options(vascore PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
qt_add_resources(vascore "vas_engine_resources"
    PREFIX "/"
    BASE resources
    FILES resources/macros/default.json resources/icons/virtual-atem-studio.svg
          resources/fonts/barlow-latin-400-normal.woff resources/fonts/barlow-latin-500-normal.woff
          resources/fonts/barlow-latin-600-normal.woff resources/fonts/barlow-latin-700-normal.woff
          resources/fonts/barlow-condensed-latin-600-normal.woff resources/fonts/barlow-condensed-latin-700-normal.woff)

# ---------------------------------------------------------------- application
qt_add_executable(virtual-atem-studio WIN32 src/main.cpp)

file(GLOB VAS_QML CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ui/qml/*.qml ui/components/*.qml ui/panels/*.qml ui/dialogs/*.qml ui/themes/*.qml)
file(GLOB VAS_QML_JS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ui/qml/*.js)
set_source_files_properties(ui/themes/Theme.qml ui/qml/I18n.qml ui/qml/UiBus.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(virtual-atem-studio
    URI VirtualAtem
    VERSION 1.0
    QML_FILES ${VAS_QML} ${VAS_QML_JS}
    SOURCES src/video/VideoView.h src/video/VideoView.cpp)
target_link_libraries(virtual-atem-studio PRIVATE vascore Qt6::Quick Qt6::QuickControls2 Qt6::Qml)
target_include_directories(virtual-atem-studio PRIVATE src/video)
set_target_properties(virtual-atem-studio PROPERTIES WIN32_EXECUTABLE ON)
if(WIN32)
    target_sources(virtual-atem-studio PRIVATE packaging/windows/app.rc)
endif()

# ---------------------------------------------------------------- tests
if(VAS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

include(cmake/Install.cmake)
include(cmake/Packaging.cmake)
