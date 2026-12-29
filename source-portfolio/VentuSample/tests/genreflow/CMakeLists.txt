cmake_minimum_required(VERSION 3.21)
project(VentuSampleGenreFlowInterop VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

add_executable(ventusample_genref_midi_interop
    test_genref_midi.c
    ../../src/compat/pytyliki-dsp/midi_file.c
)
target_include_directories(ventusample_genref_midi_interop PRIVATE
    ../../src/compat/pytyliki-dsp
)
if(MSVC)
    target_compile_options(ventusample_genref_midi_interop PRIVATE /W4 /sdl)
else()
    target_compile_options(ventusample_genref_midi_interop PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

add_test(NAME ventusample-genref-midi-interop
    COMMAND ventusample_genref_midi_interop
)
set_tests_properties(ventusample-genref-midi-interop PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)
