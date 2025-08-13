include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_library(eyehealth_platform
    src/platform_stub.cpp
)

target_include_directories(eyehealth_platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_platform 
    PUBLIC 
        eyehealth_infra
)
