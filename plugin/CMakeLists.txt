cmake_minimum_required(VERSION 3.21)
project(OpenRGBZotacRTX5070Plugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Path to an OpenRGB source checkout matching the OpenRGB you run (release_1.1 for OpenRGB 1.1)
set(OPENRGB_SRC_DIR "${CMAKE_SOURCE_DIR}/../../OpenRGB" CACHE PATH "OpenRGB source tree")
set(PLUGIN_VERSION "dev" CACHE STRING "Plugin version string")
set(PLUGIN_COMMIT "" CACHE STRING "Plugin commit string")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

add_library(OpenRGBZotacRTX5070Plugin SHARED
    ZotacRTX5070Plugin.h
    ZotacRTX5070Plugin.cpp
    ZotacRTX5070Device.h
    ZotacRTX5070Device.cpp
)

target_include_directories(OpenRGBZotacRTX5070Plugin PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${OPENRGB_SRC_DIR}
    ${OPENRGB_SRC_DIR}/RGBController
    ${OPENRGB_SRC_DIR}/dependencies/json
)

target_compile_definitions(OpenRGBZotacRTX5070Plugin PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    PLUGIN_VERSION="${PLUGIN_VERSION}"
    PLUGIN_COMMIT="${PLUGIN_COMMIT}"
)

if(MSVC)
    target_compile_options(OpenRGBZotacRTX5070Plugin PRIVATE /EHsc /permissive- /utf-8)
endif()

target_link_libraries(OpenRGBZotacRTX5070Plugin PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
