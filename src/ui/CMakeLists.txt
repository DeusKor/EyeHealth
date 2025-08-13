include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

add_eyehealth_library(eyehealth_ui
    src/ui_stub.cpp
)

target_include_directories(eyehealth_ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_ui 
    PUBLIC 
        eyehealth_infra
)

# Link wxWidgets only if available
if(HAVE_WXWIDGETS)
    target_link_libraries(eyehealth_ui PUBLIC ${wxWidgets_LIBRARIES})
    target_compile_definitions(eyehealth_ui PUBLIC HAVE_WXWIDGETS=1)
endif()
