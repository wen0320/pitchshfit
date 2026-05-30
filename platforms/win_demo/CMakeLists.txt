# Windows real-time demo (miniaudio WASAPI)

add_executable(pitchshift_demo main.cpp)

target_include_directories(pitchshift_demo PRIVATE
    ${CMAKE_SOURCE_DIR}/libpitchshifter/include
    ${CMAKE_SOURCE_DIR}/third_party/miniaudio
)

target_link_libraries(pitchshift_demo PRIVATE libpitchshifter)

# miniaudio WASAPI 需要 winmm 和 ole32
if(WIN32)
    target_link_libraries(pitchshift_demo PRIVATE winmm ole32)
endif()

target_compile_definitions(pitchshift_demo PRIVATE
    MA_NO_RUNTIME_LINKING
)
