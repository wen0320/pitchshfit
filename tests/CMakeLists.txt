# 测试程序

add_executable(test_processor test_processor.cpp)

target_include_directories(test_processor
    PRIVATE
        ${CMAKE_SOURCE_DIR}/libpitchshifter/include
        ${CMAKE_SOURCE_DIR}
)

target_link_libraries(test_processor PRIVATE libpitchshifter)

# 添加测试
add_test(NAME identity_test COMMAND test_processor
    ${CMAKE_CURRENT_SOURCE_DIR}/golden/input_440hz.wav
    ${CMAKE_CURRENT_BINARY_DIR}/output_identity.wav
    1.0)
