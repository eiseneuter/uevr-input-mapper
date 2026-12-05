cmake_minimum_required(VERSION 3.20)

project(UEVRInputMapperPlugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The UEVR plugin headers (MIT, praydog) are bundled in external/uevr.
# Set UEVR_SDK_DIR to build against another copy of them.
set(UEVR_SDK_DIR "" CACHE PATH "Path to the UEVR include directory that contains the uevr folder")

if(UEVR_SDK_DIR)
    set(UEVR_INCLUDE_DIR "${UEVR_SDK_DIR}")
else()
    set(UEVR_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/uevr")
endif()

if(NOT EXISTS "${UEVR_INCLUDE_DIR}/uevr/Plugin.hpp")
    message(FATAL_ERROR "UEVR headers not found. Expected: ${UEVR_INCLUDE_DIR}/uevr/Plugin.hpp")
endif()

add_library(UEVRInputMapperPlugin SHARED src/UEVRInputMapperPlugin.cpp)

target_include_directories(UEVRInputMapperPlugin PRIVATE "${UEVR_INCLUDE_DIR}")
target_compile_definitions(UEVRInputMapperPlugin PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(UEVRInputMapperPlugin PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/W4 /EHsc /permissive->)
