# Common compiler settings for all modules
function(set_eyehealth_properties target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    
    target_compile_features(${target} PUBLIC cxx_std_20)
    
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        # Remove /WX for now due to third-party library warnings
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
        # Remove -Werror for now due to third-party library warnings
    endif()
    
    # Enable PIC for shared libraries
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
endfunction()

# Helper to create library targets with consistent settings
function(add_eyehealth_library target)
    add_library(${target} ${ARGN})
    set_eyehealth_properties(${target})
    target_include_directories(${target} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    )
endfunction()

# Helper to create executable targets with consistent settings
function(add_eyehealth_executable target)
    add_executable(${target} ${ARGN})
    set_eyehealth_properties(${target})
endfunction()
