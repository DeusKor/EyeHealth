#include "eyehealth/infra/build_config.h"
#include <sstream>

namespace eyehealth::infra {

const char* BuildConfig::GetVersionString() {
    static std::string version = []() {
        std::ostringstream oss;
        oss << VERSION_MAJOR << "." << VERSION_MINOR << "." << VERSION_PATCH;
        return oss.str();
    }();
    return version.c_str();
}

const char* BuildConfig::GetBuildInfo() {
    static std::string info = []() {
        std::ostringstream oss;
        oss << "EyeHealth v" << GetVersionString() << "\n";
        oss << "Features:\n";
        oss << "  OpenCV: " << (HAS_OPENCV ? "YES" : "NO") << "\n";
        oss << "  GUI: " << (HAS_GUI ? "YES" : "NO") << "\n";
        oss << "  Tests: " << (HAS_TESTS ? "YES" : "NO") << "\n";
        
#ifdef EYEHEALTH_PLATFORM_WINDOWS
        oss << "Platform: Windows\n";
#elif defined(EYEHEALTH_PLATFORM_MACOS)
        oss << "Platform: macOS\n";  
#elif defined(EYEHEALTH_PLATFORM_LINUX)
        oss << "Platform: Linux\n";
#endif

#ifdef EYEHEALTH_COMPILER_MSVC
        oss << "Compiler: MSVC\n";
#elif defined(EYEHEALTH_COMPILER_CLANG)
        oss << "Compiler: Clang\n";
#elif defined(EYEHEALTH_COMPILER_GCC)
        oss << "Compiler: GCC\n";
#endif

        return oss.str();
    }();
    return info.c_str();
}

} // namespace eyehealth::infra
