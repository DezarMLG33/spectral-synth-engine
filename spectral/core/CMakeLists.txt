cmake_minimum_required(VERSION 3.20)

# ─── Fix #1: target de Clang ANTES de project() ───
if(WIN32 AND NOT DEFINED CMAKE_CXX_COMPILER_TARGET)
    if("${CMAKE_CXX_COMPILER}" MATCHES "clang" OR "$ENV{CXX}" MATCHES "clang")
        message(STATUS "Clang detectado en Windows: forzando target x86_64-w64-mingw32")
        set(CMAKE_CXX_COMPILER_TARGET "x86_64-w64-mingw32" CACHE STRING "" FORCE)
    endif()
endif()

project(SpectralCore LANGUAGES CXX)

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE "${CCACHE_PROGRAM}")
    message(STATUS "ccache enabled: ${CCACHE_PROGRAM}")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
    message(STATUS "Defaulting CMAKE_BUILD_TYPE to Release")
endif()

set(SPECTRAL_WIN_GNU_LIKE FALSE)
if(WIN32 AND NOT MSVC)
    set(SPECTRAL_WIN_GNU_LIKE TRUE)
endif()

# ─── Fix #2: SSE solo en GNU-like; en MSVC x64 es implícito ───
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    add_compile_options(-msse2 -msse4.1)
endif()

if(MSVC)
    add_compile_options(/W4 /permissive- /Zc:__cplusplus)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type -Wno-unused-parameter)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-Wno-unknown-warning-option)
    endif()
    if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        add_link_options(-static-libgcc -static-libstdc++)
    endif()
endif()

option(SPECTRAL_ENABLE_SANITIZERS "Enable ASan/UBSan in Debug builds" OFF)
if(SPECTRAL_ENABLE_SANITIZERS)
    if(MSVC AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address>
                            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address>)
        message(STATUS "Sanitizers: clang-cl ASan enabled")
    elseif(MSVC)
        add_compile_options($<$<CONFIG:Debug>:/fsanitize=address>)
        add_link_options($<$<CONFIG:Debug>:/fsanitize=address>)
        message(STATUS "Sanitizers: MSVC ASan enabled")
    elseif(SPECTRAL_WIN_GNU_LIKE)
        message(WARNING "Sanitizers: no soportados en toolchain GNU-like de Windows. Omitiendo.")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        add_compile_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>
                            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
        add_link_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)
        message(STATUS "Sanitizers: ASan+UBSan enabled")
    endif()
endif()

if(MSVC)
    add_compile_options(
        $<$<CONFIG:Debug>:/Zi>       $<$<CONFIG:Debug>:/Ob1>    $<$<CONFIG:Debug>:/Od>
        $<$<CONFIG:Release>:/O2>     $<$<CONFIG:Release>:/Ob2>  $<$<CONFIG:Release>:/DNDEBUG>
        $<$<CONFIG:RelWithDebInfo>:/O2> $<$<CONFIG:RelWithDebInfo>:/Zi> $<$<CONFIG:RelWithDebInfo>:/DNDEBUG>
        $<$<CONFIG:MinSizeRel>:/O1>  $<$<CONFIG:MinSizeRel>:/DNDEBUG>
    )
    add_link_options($<$<CONFIG:Debug>:/DEBUG:FULL>)
else()
    add_compile_options(
        $<$<CONFIG:Debug>:-O0>       $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Release>:-O3>     $<$<CONFIG:Release>:-DNDEBUG>
        $<$<CONFIG:RelWithDebInfo>:-O2> $<$<CONFIG:RelWithDebInfo>:-g> $<$<CONFIG:RelWithDebInfo>:-DNDEBUG>
        $<$<CONFIG:MinSizeRel>:-Os>  $<$<CONFIG:MinSizeRel>:-DNDEBUG>
    )
endif()

set(VITAL_KISSFFT "${CMAKE_CURRENT_SOURCE_DIR}/../../vital-upstream/third_party/kissfft")
set(VITAL_JSON    "${CMAKE_CURRENT_SOURCE_DIR}/../../vital-upstream/third_party/json")

if(NOT EXISTS "${VITAL_KISSFFT}")
    message(FATAL_ERROR "No se encontró kissfft en: ${VITAL_KISSFFT}")
endif()
if(NOT EXISTS "${VITAL_JSON}")
    message(FATAL_ERROR "No se encontró json en: ${VITAL_JSON}")
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${VITAL_KISSFFT}
    ${VITAL_JSON}
)

set(CORE_SOURCES
    src/poly_values.cpp
    src/processor.cpp
    src/value.cpp
    src/line_generator.cpp
    src/wave_frame.cpp
    src/wavetable.cpp
    src/synth_oscillator.cpp
    src/digital_svf.cpp
    src/ladder_filter.cpp
    src/diode_filter.cpp
    src/dirty_filter.cpp
    src/sallen_key_filter.cpp
    src/comb_filter.cpp
    src/formant_filter.cpp
    src/formant_manager.cpp
    src/phaser_filter.cpp
    src/one_pole_filter.cpp
    src/memory.cpp
    src/iir_halfband_decimator.cpp
    src/envelope.cpp
    src/synth_lfo.cpp
    src/random_lfo.cpp
    src/modulation_connection_processor.cpp
    src/voice_handler.cpp
    src/synth_voice_handler.cpp
    src/sound_engine.cpp
    src/parameter_registry.cpp
    src/preset_loader.cpp
    src/decimator.cpp
    src/stereo_encoder.cpp
    src/smooth_volume.cpp
    src/peak_meter.cpp
    src/sample_source.cpp
    src/chorus.cpp
    src/flanger.cpp
    src/reverb.cpp
    src/delay.cpp
    src/distortion.cpp
    src/compressor.cpp
    src/linkwitz_riley_filter.cpp
    src/c_api.cpp
    src/vocal_tract.cpp
    src/modulation_matrix.cpp
)

add_library(spectral_core STATIC ${CORE_SOURCES})

install(TARGETS spectral_core ARCHIVE DESTINATION lib LIBRARY DESTINATION lib)
install(DIRECTORY include/spectral/ DESTINATION include/spectral FILES_MATCHING PATTERN "*.h")

# ─── CLI renderer ───
add_executable(spectral_render src/spectral_render.cpp)
target_link_libraries(spectral_render spectral_core)
target_include_directories(spectral_render PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${VITAL_KISSFFT}
    ${VITAL_JSON}
)

add_executable(spectral_benchmark src/spectral_benchmark.cpp)
target_link_libraries(spectral_benchmark spectral_core)
target_include_directories(spectral_benchmark PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${VITAL_KISSFFT}
    ${VITAL_JSON}
)

option(SPECTRAL_BUILD_TESTS "Build unit tests" ON)
if(SPECTRAL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()