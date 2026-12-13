cmake_minimum_required(VERSION 3.20)
project(SpectralCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    add_compile_options(-msse2 -msse4.1)
    add_definitions(-D__SSE2__ -D__SSE4_1__)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3)
endif()

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type)
    if(MINGW)
        add_link_options(-static-libgcc -static-libstdc++)
    endif()
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../vital-upstream/third_party/kissfft
    ${CMAKE_CURRENT_SOURCE_DIR}/../../vital-upstream/third_party/json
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
)

add_library(spectral_core STATIC ${CORE_SOURCES})

install(TARGETS spectral_core
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib)
install(DIRECTORY include/spectral/
        DESTINATION include/spectral
        FILES_MATCHING PATTERN "*.h")

option(SPECTRAL_BUILD_TESTS "Build unit tests" ON)
if(SPECTRAL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()