include(${CMAKE_SOURCE_DIR}/cmake/EyeHealthCommon.cmake)

# Base vision library sources
set(VISION_SOURCES
    src/vision_stub.cpp
    src/ear_calculator.cpp
    src/mock_landmark_detector.cpp
)

# Add OpenCV sources if available
if(HAVE_OPENCV)
    list(APPEND VISION_SOURCES
        src/opencv_camera_capture.cpp
    )
endif()

add_eyehealth_library(eyehealth_vision ${VISION_SOURCES})

target_include_directories(eyehealth_vision PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(eyehealth_vision 
    PUBLIC 
        eyehealth_infra
)

# Link OpenCV if available
if(HAVE_OPENCV)
    target_link_libraries(eyehealth_vision 
        PUBLIC 
            ${OpenCV_LIBS}
    )
    target_include_directories(eyehealth_vision
        PRIVATE
            ${OpenCV_INCLUDE_DIRS}
    )
endif()
