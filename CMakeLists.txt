cmake_minimum_required(VERSION 3.14)
project(pitchshift-port VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# FFT backend 选择
# 目前统一使用 stb 作为默认（pffft 待集成）
# 可手动指定: cmake -DFFT_BACKEND=vDSP ..
if(NOT DEFINED FFT_BACKEND)
    set(FFT_BACKEND "stb" CACHE STRING "FFT backend: stb, pffft, vDSP")
endif()

add_subdirectory(libpitchshifter)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

option(BUILD_PLATFORM_DEMOS "Build platform-specific demo apps" ON)

if(BUILD_PLATFORM_DEMOS AND WIN32)
    add_subdirectory(platforms/win_demo)
endif()
