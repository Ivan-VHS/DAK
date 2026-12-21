if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.21)
    project(DakProductionReadiness VERSION 1.0.0 LANGUAGES C)
    include(CTest)
endif()

add_library(dak_production_readiness STATIC
    src/readiness.c
    include/dak/production_readiness.h
)
target_include_directories(dak_production_readiness PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(dak_production_readiness PUBLIC c_std_11)
set_target_properties(dak_production_readiness PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_executable(dak-readiness src/main.c)
target_link_libraries(dak-readiness PRIVATE dak_production_readiness)
target_compile_features(dak-readiness PRIVATE c_std_11)

if(MSVC)
    target_compile_options(dak_production_readiness PRIVATE /W4 /sdl)
    target_compile_options(dak-readiness PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_production_readiness PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
    target_compile_options(dak-readiness PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    foreach(target dak_production_readiness dak-readiness)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endforeach()
endif()

if(BUILD_TESTING)
    add_executable(dak-production-readiness-tests tests/test_readiness.c)
    target_link_libraries(dak-production-readiness-tests PRIVATE dak_production_readiness)
    target_compile_features(dak-production-readiness-tests PRIVATE c_std_11)
    if(MSVC)
        target_compile_options(dak-production-readiness-tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak-production-readiness-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak-production-readiness-tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak-production-readiness-tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-production-readiness-contracts
        COMMAND dak-production-readiness-tests
    )
    add_test(NAME dak-production-readiness-catalog
        COMMAND dak-readiness validate ${CMAKE_CURRENT_SOURCE_DIR}/data/catalog.tsv
    )
    add_test(NAME dak-production-readiness-empty-os-ledger
        COMMAND dak-readiness report os
            ${CMAKE_CURRENT_SOURCE_DIR}/data/catalog.tsv
            ${CMAKE_CURRENT_SOURCE_DIR}/data/evidence.template.tsv --json
    )
    set_tests_properties(dak-production-readiness-empty-os-ledger PROPERTIES
        WILL_FAIL TRUE
    )
    add_test(NAME dak-production-readiness-empty-app-ledger
        COMMAND dak-readiness report app
            ${CMAKE_CURRENT_SOURCE_DIR}/data/catalog.tsv
            ${CMAKE_CURRENT_SOURCE_DIR}/data/evidence.template.tsv --json
    )
    set_tests_properties(dak-production-readiness-empty-app-ledger PROPERTIES
        WILL_FAIL TRUE
    )

    # Exercise the real Reaper policy interpreter when its project checkout is present.
    if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND
       EXISTS "${CMAKE_SOURCE_DIR}/projects/reaper/reaper/__main__.py")
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME dak-production-readiness-reaper-policy
                COMMAND ${Python3_EXECUTABLE} -m reaper ../../policy/tests/production_readiness_222_tests.rpr
            )
            set_tests_properties(dak-production-readiness-reaper-policy PROPERTIES
                WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/projects/reaper"
            )
        endif()
    endif()
endif()
