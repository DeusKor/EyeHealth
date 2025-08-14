include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_library(eyehealth_infra
    src/logging.cpp
    src/config.cpp
    src/event_bus.cpp
    src/build_config.cpp
)

target_include_directories(eyehealth_infra PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_infra 
    PUBLIC 
        spdlog::spdlog
        nlohmann_json::nlohmann_json
)
