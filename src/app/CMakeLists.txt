include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_executable(eyehealth
    main.cpp
)

target_link_libraries(eyehealth 
    PRIVATE
        eyehealth_infra
        eyehealth_platform
        eyehealth_vision
        eyehealth_core
        eyehealth_ui
)
