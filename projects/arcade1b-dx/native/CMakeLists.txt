cmake_minimum_required(VERSION 3.21)
project(DakArcade1BDX VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DAK_ARCADE1B_ENABLE_SANITIZERS
       "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DAK_ARCADE1B_BUILD_APPS
       "Build the three standalone one-button games" ON)

set(ARCADE1B_ROOT "\${CMAKE_CURRENT_LIST_DIR}/../../..")
set(ARCADE1B_INCLUDE "\${ARCADE1B_ROOT}/include")
set(ARCADE1B_CORE_SOURCE "\${ARCADE1B_ROOT}/src/arcade1b.c")

add_library(dak_arcade1b_dx SHARED
    \${ARCADE1B_CORE_SOURCE}
    \${ARCADE1B_INCLUDE}/dak/arcade1b/arcade1b.h
)
target_compile_definitions(dak_arcade1b_dx PRIVATE DAK_ARCADE1B_BUILD_DLL)
target_include_directories(dak_arcade1b_dx PUBLIC \${ARCADE1B_INCLUDE})

add_library(dak_arcade1b_core STATIC
    \${ARCADE1B_CORE_SOURCE}
    \${ARCADE1B_INCLUDE}/dak/arcade1b/arcade1b.h
)
target_include_directories(dak_arcade1b_core PUBLIC \${ARCADE1B_INCLUDE})
set_target_properties(dak_arcade1b_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

foreach(target dak_arcade1b_dx dak_arcade1b_core)
    if(MSVC)
        target_compile_options(\${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(\${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endforeach()

if(DAK_ARCADE1B_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target dak_arcade1b_dx dak_arcade1b_core)
            target_compile_options(\${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(\${target} INTERFACE
                -fsanitize=address,undefined
            )
        endforeach()
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(dak_arcade1b_dx_tests
        \${CMAKE_CURRENT_LIST_DIR}/../../../tests/test_arcade1b.c
    )
    target_link_libraries(dak_arcade1b_dx_tests PRIVATE dak_arcade1b_core)
    set_target_properties(dak_arcade1b_dx_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_arcade1b_dx_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_arcade1b_dx_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ARCADE1B_ENABLE_SANITIZERS)
        target_compile_options(dak_arcade1b_dx_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_arcade1b_dx_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-arcade1b-dx-core COMMAND dak_arcade1b_dx_tests)
endif()

if(DAK_ARCADE1B_BUILD_APPS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)

    function(add_arcade1b_game target game_kind game_title)
        add_executable(\${target} quick_game_host.cpp)
        target_link_libraries(\${target} PRIVATE Qt6::Widgets dak_arcade1b_core)
        target_compile_features(\${target} PRIVATE cxx_std_17)
        target_compile_definitions(\${target} PRIVATE
            DAK_ARCADE1B_GAME_KIND=\${game_kind}
            DAK_ARCADE1B_GAME_NAME="\${game_title}"
        )
        if(MSVC)
            target_compile_options(\${target} PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(\${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
        install(TARGETS \${target} RUNTIME DESTINATION bin)
        if(BUILD_TESTING)
            add_test(NAME \${target}-smoke COMMAND \${target} --self-test)
            set_tests_properties(\${target}-smoke PROPERTIES
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                TIMEOUT 20
            )
        endif()
    endfunction()

    add_arcade1b_game(pendulum_latch 1 "Pendulum Latch")
    add_arcade1b_game(phase_shift 2 "Phase Shift")
    add_arcade1b_game(pulse_vault 3 "Pulse Vault")
endif()

install(TARGETS dak_arcade1b_dx dak_arcade1b_core
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)
install(DIRECTORY \${ARCADE1B_INCLUDE}/dak/arcade1b DESTINATION include)
