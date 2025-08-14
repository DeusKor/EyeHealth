/**
 * @file build_config.h
 * @brief Build-time configuration and feature flags
 */

#pragma once

// Build configuration - hardcoded for now
#define EYEHEALTH_VERSION_MAJOR 1
#define EYEHEALTH_VERSION_MINOR 0
#define EYEHEALTH_VERSION_PATCH 0

// Feature flags - Phase 2: OpenCV and GUI enabled
#define HAVE_OPENCV         // OpenCV 4.11.0 enabled  
#define HAVE_WXWIDGETS      // wxWidgets 3.3.0 enabled
#define BUILD_TESTS         // Always enabled

// Platform detection
#ifdef _WIN32
    #define EYEHEALTH_PLATFORM_WINDOWS
#elif defined(__APPLE__)
    #define EYEHEALTH_PLATFORM_MACOS
#elif defined(__linux__)
    #define EYEHEALTH_PLATFORM_LINUX
#endif

// Compiler detection
#ifdef _MSC_VER
    #define EYEHEALTH_COMPILER_MSVC
#elif defined(__clang__)
    #define EYEHEALTH_COMPILER_CLANG
#elif defined(__GNUC__)
    #define EYEHEALTH_COMPILER_GCC
#endif

namespace eyehealth::infra {

/**
 * @brief Build information and feature availability
 */
class BuildConfig {
public:
    // Version information
    static constexpr int VERSION_MAJOR = EYEHEALTH_VERSION_MAJOR;
    static constexpr int VERSION_MINOR = EYEHEALTH_VERSION_MINOR;
    static constexpr int VERSION_PATCH = EYEHEALTH_VERSION_PATCH;
    
    // Feature availability
    static constexpr bool HAS_OPENCV = 
#ifdef HAVE_OPENCV
        true;
#else
        false;
#endif

    static constexpr bool HAS_GUI = 
#ifdef HAVE_WXWIDGETS
        true;
#else
        false;
#endif

    static constexpr bool HAS_TESTS = 
#ifdef BUILD_TESTS
        true;
#else
        false;
#endif
    
    /**
     * @brief Get version string
     */
    static const char* GetVersionString();
    
    /**
     * @brief Get build configuration summary
     */
    static const char* GetBuildInfo();
};

} // namespace eyehealth::infra
