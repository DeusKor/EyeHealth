include(GoogleTest)

# Test infrastructure module
add_executable(test_infra
    test_logging.cpp
    test_config.cpp
    test_event_bus.cpp
)

target_link_libraries(test_infra
    PRIVATE
        eyehealth_infra
        gtest_main
        gtest
)

target_include_directories(test_infra PRIVATE
    ${CMAKE_SOURCE_DIR}/src/infra/include
)

gtest_discover_tests(test_infra)

# Test vision module (Phase 1)
add_executable(test_vision
    test_ear_calculator.cpp
)

target_link_libraries(test_vision
    PRIVATE
        eyehealth_vision
        eyehealth_infra
        gtest_main
        gtest
)

target_include_directories(test_vision PRIVATE
    ${CMAKE_SOURCE_DIR}/src/vision/include
)

gtest_discover_tests(test_vision)

# Test core module (Phase 1)
add_executable(test_core
    test_blink_analyzer.cpp
)

target_link_libraries(test_core
    PRIVATE
        eyehealth_core
        eyehealth_vision
        eyehealth_infra
        gtest_main
        gtest
)

target_include_directories(test_core PRIVATE
    ${CMAKE_SOURCE_DIR}/src/core/include
    ${CMAKE_SOURCE_DIR}/src/vision/include
)

gtest_discover_tests(test_core)
