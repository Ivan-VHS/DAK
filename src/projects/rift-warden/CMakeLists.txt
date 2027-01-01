cmake_minimum_required(VERSION 3.20)

project(RiftWarden VERSION 0.1.0 LANGUAGES C)

include(CTest)
include(FetchContent)

option(RW_FETCH_HOPE_YOU_RISE "Fetch and link the pinned HopeYouRise engine" ON)
option(RW_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(RW_FETCH_HOPE_YOU_RISE)
    set(HYR_ENABLE_JOLT_PHYSICS OFF CACHE BOOL "Disable optional Jolt backend for the first deterministic slice" FORCE)
    set(HYR_BUILD_TOOLS OFF CACHE BOOL "Do not build unrelated HYR tools" FORCE)

    FetchContent_Declare(
        hope_you_rise
        GIT_REPOSITORY https://github.com/Ivan-VHS/HopeYouRise.git
        GIT_TAG 3a66ce6fe97b7a393c1bc4d063dd30db9b7eb17caa0ca326ea5c68cd053174c0
        GIT_SHALLOW FALSE
        SOURCE_SUBDIR src/engine/hyr
    )
    FetchContent_MakeAvailable(hope_you_rise)
endif()

add_library(rift_warden_core STATIC
    src/fixed_duel.c
    include/rift_warden/fixed_duel.h
)
target_include_directories(rift_warden_core PUBLIC include)
target_compile_features(rift_warden_core PUBLIC c_std_17)
set_target_properties(rift_warden_core PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(TARGET hyr)
    target_sources(rift_warden_core PRIVATE src/hyr_input_adapter.c)
    target_link_libraries(rift_warden_core PUBLIC hyr)
    target_compile_definitions(rift_warden_core PUBLIC RW_HAS_HYR=1)
endif()

if(MSVC)
    target_compile_options(rift_warden_core PRIVATE /W4 /sdl)
else()
    target_compile_options(rift_warden_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(RW_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(rift_warden_core PUBLIC
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(rift_warden_core PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(rift_warden_tests tests/test_fixed_duel.c)
    target_link_libraries(rift_warden_tests PRIVATE rift_warden_core)
    if(MSVC)
        target_compile_options(rift_warden_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(rift_warden_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME rift-warden-fixed-duel COMMAND rift_warden_tests)

    if(TARGET hyr)
        add_executable(rift_warden_hyr_input_tests tests/test_hyr_input_adapter.c)
        target_link_libraries(rift_warden_hyr_input_tests PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(rift_warden_hyr_input_tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(rift_warden_hyr_input_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME rift-warden-hyr-input COMMAND rift_warden_hyr_input_tests)
    endif()
endif()

install(TARGETS rift_warden_core ARCHIVE DESTINATION lib)
install(DIRECTORY include/rift_warden DESTINATION include)
install(DIRECTORY data/ DESTINATION share/rift-warden)
