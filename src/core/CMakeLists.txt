include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_library(eyehealth_core
    src/core_stub.cpp
    src/blink_analyzer.cpp
)

target_include_directories(eyehealth_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_core 
    PUBLIC 
        eyehealth_infra
        eyehealth_vision
)
