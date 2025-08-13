include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_library(eyehealth_vision
    src/vision_stub.cpp
    src/ear_calculator.cpp
)

target_include_directories(eyehealth_vision PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_vision 
    PUBLIC 
        eyehealth_infra
)
