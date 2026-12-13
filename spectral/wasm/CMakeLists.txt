#==============================================================================
# Spectral Synth WebAssembly — CMake configuration
#
# REQUIRES: Emscripten SDK (https://emscripten.org/)
#
# Before building:
#   1. Install Emscripten SDK
#   2. Activate: source ./emsdk_env.sh (or emsdk_env.bat on Windows)
#   3. Build: cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=<emsdk>/cmake/Modules/Platform/Emscripten.cmake -DCMAKE_BUILD_TYPE=Release
#==============================================================================

cmake_minimum_required(VERSION 3.20)
project(SpectralSynthWASM LANGUAGES CXX)

if(NOT DEFINED EMSDK)
    if(DEFINED ENV{EMSDK})
        set(EMSDK "$ENV{EMSDK}")
    else()
        set(EMSDK "" CACHE PATH "Path to Emscripten SDK")
    endif()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)

# Emscripten-specific flags
add_compile_options(-sWASM=1 -sALLOW_MEMORY_GROWTH=1 -sEXPORTED_FUNCTIONS='["_init_spectral", "_render_spectral", "_note_on", "_note_off", "_set_parameter"]')
add_compile_options(-sEXPORTED_RUNTIME_METHODS='["ccall", "cwrap"]')
add_compile_options(-sMODULARIZE=1 -sEXPORT_NAME="SpectralSynthModule")
add_compile_options(-O3 -DNDEBUG)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/../core/include
    ${CMAKE_SOURCE_DIR}/../core/../../vital-upstream/third_party/kissfft
    ${CMAKE_SOURCE_DIR}/../core/../../vital-upstream/third_party/json
)

# Link against spectral_core (compiled for Emscripten)
add_library(spectral_core STATIC IMPORTED)
set_target_properties(spectral_core PROPERTIES
    IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/../core/build/wasm/libspectral_core.a"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/../core/include"
)

# WASM module target
add_executable(SpectralSynthWASM
    src/spectral_bindings.cpp
)

target_link_libraries(SpectralSynthWASM PRIVATE spectral_core)

# Output HTML + JS + WASM
set_target_properties(SpectralSynthWASM PROPERTIES
    SUFFIX ".html"
    LINK_FLAGS "-sMINIFY=1 --preload-file ../presets/@/presets"
)

install(PROGRAMS SpectralSynthWASM DESTINATION .)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/html/ DESTINATION .)
