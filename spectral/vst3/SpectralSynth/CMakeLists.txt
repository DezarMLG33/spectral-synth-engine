#==============================================================================
# Spectral Synth VST3 — CMake configuration
#
# REQUIRES: Steinberg VST3 SDK (https://developer.steinberg.com/display/vst3pl/Download+the+VST+3+SDK)
#
# Before building:
#   1. Download and extract the VST3 SDK
#   2. Set VST3_SDK_PATH environment variable or edit the path below
#   3. Build: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVST3_SDK_PATH=<path>
#==============================================================================

cmake_minimum_required(VERSION 3.20)
project(SpectralSynthVST3 LANGUAGES CXX)

# VST3 SDK path
if(NOT DEFINED VST3_SDK_PATH)
    if(DEFINED ENV{VST3_SDK_PATH})
        set(VST3_SDK_PATH "$ENV{VST3_SDK_PATH}")
    else()
        set(VST3_SDK_PATH "C:/vstsdk3" CACHE PATH "Path to Steinberg VST3 SDK")
    endif()
endif()

if(NOT EXISTS "${VST3_SDK_PATH}")
    message(FATAL_ERROR "VST3 SDK not found at: ${VST3_SDK_PATH}. "
        "Download from https://developer.steinberg.com/display/vst3pl/Download+the+VST+3+SDK")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Platform-specific flags
if(MSVC)
    add_compile_options(/W4 /permissive- /Zc:__cplusplus /bigobj)
    add_link_options(/DEF:"SpectralSynth.def")
elseif(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type -Wno-unused-parameter)
    add_compile_options(-msse2 -msse4.1)
    add_link_options(-static-libgcc -static-libstdc++)
    add_link_options(-Wl,--output-def,SpectralSynth.def)
endif()

# Include directories
include_directories(
    ${VST3_SDK_PATH}/public.sdk/source
    ${VST3_SDK_PATH}/public.sdk/source/main
    ${VST3_SDK_PATH}/public.sdk/source/vst
    ${VST3_SDK_PATH}/public.sdk/source/vst/vstparam
    ${VST3_SDK_PATH}/public.sdk/source/vst/vstaudioeffect
    ${VST3_SDK_PATH}/base/source
    ${CMAKE_SOURCE_DIR}/../../core/include
    ${CMAKE_SOURCE_DIR}/../../core/../../vital-upstream/third_party/kissfft
    ${CMAKE_SOURCE_DIR}/../../core/../../vital-upstream/third_party/json
)

# Link against the static spectral_core library
add_library(spectral_core STATIC IMPORTED)
set_target_properties(spectral_core PROPERTIES
    IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/../../core/build/${CMAKE_BUILD_TYPE}/libspectral_core.a"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/../../core/include"
)

# VST3 Plugin target
add_library(SpectralSynth MODULE
    source/SpectralSynthPlugin.cpp
    source/SpectralSynthProcessor.cpp
    source/SpectralSynthController.cpp
    source/module.cpp
)

target_link_libraries(SpectralSynth PRIVATE spectral_core)

# Output as .vst3 bundle
if(APPLE)
    set_target_properties(SpectralSynth PROPERTIES
        PREFIX ""
        SUFFIX ".vst3"
        BUNDLE true
        BUNDLE_EXTENSION ".vst3"
        MACOSX_BUNDLE_INFO_PLIST "resources/Info.plist"
    )
elseif(WIN32)
    set_target_properties(SpectralSynth PROPERTIES
        PREFIX ""
        SUFFIX ".vst3"
        OUTPUT_NAME "SpectralSynth"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/SpectralSynth.vst3/Contents/x86_64-win"
    )
endif()

# Install to VST3 plugin directory
install(TARGETS SpectralSynth
    LIBRARY DESTINATION .
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY resources/ DESTINATION "SpectralSynth.vst3/Contents/Resources")
