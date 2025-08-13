cmake_minimum_required(VERSION 3.20)
project(EyeHealth
    VERSION 1.0.0
    DESCRIPTION "Desktop Eye Health Monitoring Application"
    LANGUAGES CXX
)

# C++20 standard required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Global compiler flags (less aggressive for Phase 0)
if(MSVC)
    add_compile_options(/W4)
    add_compile_definitions(_WIN32_WINNT=0x0A00)  # Windows 10
else()
    add_compile_options(-Wall -Wextra)
endif()

# Build configuration
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include custom CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# Options
option(BUILD_TESTS "Build unit tests" ON)
option(WITH_CAMERA_TESTS "Enable camera integration tests" OFF)

# Third party dependencies
include(FetchContent)

# spdlog for logging
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.12.0
    GIT_SHALLOW TRUE
)

# nlohmann/json for configuration
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

# GoogleTest for unit testing
if(BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
        GIT_SHALLOW TRUE
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(spdlog nlohmann_json)
if(BUILD_TESTS)
    FetchContent_MakeAvailable(googletest)
    enable_testing()
    include(GoogleTest)
endif()

# Find system dependencies (wxWidgets optional for Phase 0)
find_package(wxWidgets COMPONENTS core base)
if(wxWidgets_FOUND)
    include(${wxWidgets_USE_FILE})
    set(HAVE_WXWIDGETS ON)
    message(STATUS "wxWidgets found - GUI components enabled")
else()
    set(HAVE_WXWIDGETS OFF)
    message(STATUS "wxWidgets not found - building without GUI (Phase 0 only)")
endif()

# Source modules
add_subdirectory(src/infra)
add_subdirectory(src/platform)
add_subdirectory(src/vision)
add_subdirectory(src/core)
add_subdirectory(src/ui)
add_subdirectory(src/app)

# Tests
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
