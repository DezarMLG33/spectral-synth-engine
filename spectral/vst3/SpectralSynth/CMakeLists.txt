#==============================================================================
# Spectral Synth VST3 — CMake configuration (rewritten for VST3 SDK 3.8.1+)
#
# Uses Steinberg's smtg_add_vst3plugin macro which handles bundle creation,
# platform-specific output paths, and SDK linking automatically.
#==============================================================================

cmake_minimum_required(VERSION 3.25)
project(SpectralSynthVST3 LANGUAGES CXX VERSION 1.0.0)

# VST3 SDK path - must point to the SDK root (contains CMakeLists.txt with project(vstsdk))
if(NOT DEFINED VST3_SDK_PATH)
    if(DEFINED ENV{VST3_SDK_PATH})
        set(VST3_SDK_PATH "$ENV{VST3_SDK_PATH}")
    else()
        set(VST3_SDK_PATH "C:/Users/User/Downloads/vst-sdk_3.8.1_build-84_2026-08-11/VST_SDK/vst3sdk" CACHE PATH "Path to Steinberg VST3 SDK")
    endif()
endif()

if(NOT EXISTS "${VST3_SDK_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "VST3 SDK not found at: ${VST3_SDK_PATH}. Expected SDK root with CMakeLists.txt")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Platform-specific flags for MinGW
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type -Wno-unused-parameter)
    add_compile_options(-msse2 -msse4.1)
    # Statically link all MinGW runtime DLLs (libgcc, libstdc++, libwinpthread)
    # so the plugin is self-contained and loads on hosts that do not ship the
    # MinGW runtime on PATH (e.g. FL Studio). Only Windows system DLLs remain.
    add_link_options(-static -static-libgcc -static-libstdc++ -Wl,--no-undefined)
endif()

# Disable all SDK examples and optional components to keep build minimal
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_ADD_VST3_UTILITIES OFF CACHE BOOL "" FORCE)

# MinGW workaround: std::aligned_alloc not available in libstdc++, use posix_memalign
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_definitions(SMTG_ALIGNED_ALLOC_USE_POSIX_MEMALIGN=1)
endif()

# Add VST3 SDK as subdirectory - this defines targets: sdk, sdk_common, pluginterfaces, base, cmake_modules
add_subdirectory(${VST3_SDK_PATH} ${CMAKE_BINARY_DIR}/vstsdk)

# Spectral core static library
# Ninja single-config builds put library directly in build/
add_library(spectral_core STATIC IMPORTED)
set_target_properties(spectral_core PROPERTIES
    IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/../../core/build/libspectral_core.a"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/../../core/include"
)

# Vital upstream third-party includes needed by spectral_core
# Workspace root is C:/Users/User/Documents/aplicacion rea
set(WORKSPACE_ROOT "C:/Users/User/Documents/aplicacion rea" CACHE INTERNAL "Workspace root")
target_include_directories(spectral_core INTERFACE
    "${WORKSPACE_ROOT}/vital-upstream/third_party/kissfft"
    "${WORKSPACE_ROOT}/vital-upstream/third_party/json"
)

# VST3 Plugin target using Steinberg's macro
# This creates a MODULE library and handles .vst3 bundle creation
smtg_add_vst3plugin(SpectralSynth
    PACKAGE_NAME "Spectral Synth"
    SOURCES_LIST
        source/SpectralSynth.h
        source/SpectralSynth.cpp
        source/SpectralCanvas.h
        source/SpectralCanvas.cpp
        source/SpectralEditor.h
        source/SpectralEditor.cpp
        source/module.cpp
        ${VST3_SDK_PATH}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
)

# Link against spectral_core and SDK targets
# gdiplus/gdi32/user32 provide the native editor rendering.
target_link_libraries(SpectralSynth PRIVATE
    spectral_core
    sdk
    sdk_common
    pluginterfaces
    base
    gdiplus
    gdi32
    user32
)

# Add SDK base include directory and public.sdk/source for hosting headers
target_include_directories(SpectralSynth PRIVATE
    "${VST3_SDK_PATH}"
    "${VST3_SDK_PATH}/public.sdk/source"
)

# Ensure C++17 and SSE flags propagate
target_compile_options(SpectralSynth PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-msse2 -msse4.1>
)

# Copy parameter JSON to plugin bundle for runtime loading
add_custom_command(TARGET SpectralSynth POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:SpectralSynth>/../Resources"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/../../params/vital_parameters.json"
        "$<TARGET_FILE_DIR:SpectralSynth>/../Resources/vital_parameters.json"
    COMMENT "Copying vital_parameters.json to plugin bundle Resources"
)