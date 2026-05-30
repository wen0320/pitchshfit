# libpitchshifter - 纯 C++11 音频变调核心库

set(LIBPITCHSHIFTER_SOURCES
    src/Processor.cpp
    src/EnvelopeSeparator.cpp
    src/TransientDetector.cpp
)

set(PFFFT_SOURCES "")

# FFT backend
if(FFT_BACKEND STREQUAL "vDSP")
    list(APPEND LIBPITCHSHIFTER_SOURCES src/fft/FFT_vDSP.cpp)
elseif(FFT_BACKEND STREQUAL "pffft")
    list(APPEND LIBPITCHSHIFTER_SOURCES src/fft/FFT_pffft.cpp)
    set(PFFFT_SOURCES
        ${CMAKE_SOURCE_DIR}/third_party/pffft/pffft.c
    )
else()
    list(APPEND LIBPITCHSHIFTER_SOURCES src/fft/FFT_stb.cpp)
endif()

add_library(libpitchshifter ${LIBPITCHSHIFTER_SOURCES} ${PFFFT_SOURCES})

# FFT 后端宏定义
if(FFT_BACKEND STREQUAL "vDSP")
    target_compile_definitions(libpitchshifter PRIVATE PITCHSHIFTER_FFT_VDSP)
elseif(FFT_BACKEND STREQUAL "pffft")
    target_compile_definitions(libpitchshifter PRIVATE PITCHSHIFTER_FFT_PFFFT)
else()
    target_compile_definitions(libpitchshifter PRIVATE PITCHSHIFTER_FFT_STB)
endif()

target_include_directories(libpitchshifter
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# stb_fft 头文件路径（仅 stb 后端需要）
if(FFT_BACKEND STREQUAL "stb")
    target_include_directories(libpitchshifter PRIVATE ${CMAKE_SOURCE_DIR})
endif()

# pffft 头文件路径（仅 pffft 后端需要）
if(FFT_BACKEND STREQUAL "pffft")
    target_include_directories(libpitchshifter PRIVATE ${CMAKE_SOURCE_DIR}/third_party/pffft)
endif()

# Apple Accelerate 框架
if(FFT_BACKEND STREQUAL "vDSP")
    find_library(ACCELERATE_FRAMEWORK Accelerate REQUIRED)
    target_link_libraries(libpitchshifter PRIVATE ${ACCELERATE_FRAMEWORK})
endif()

# 安装
install(TARGETS libpitchshifter
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)
install(DIRECTORY include/ DESTINATION include)
