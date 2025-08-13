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
