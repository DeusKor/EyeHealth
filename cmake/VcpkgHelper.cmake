# CMake vcpkg toolchain helper
# This file helps CMake find vcpkg packages on Windows

# Set vcpkg toolchain file if not already set and vcpkg exists
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
    message(STATUS "Using local vcpkg toolchain")
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
    set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "")
elseif(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    message(STATUS "No vcpkg toolchain found - OpenCV will be disabled")
    set(WITH_OPENCV OFF CACHE BOOL "" FORCE)
endif()
