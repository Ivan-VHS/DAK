# Runtime Capability Completion native core.
# This target is shared by the root build and the Qt desktop build.
if(TARGET dak_event_journal)
    set(DAK_RCC_JOURNAL_TARGET dak_event_journal)
else()
    add_library(dak_rcc_event_journal STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../foundation/event_journal.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../foundation/event_journal.h"
    )
    target_include_directories(dak_rcc_event_journal PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../foundation"
    )
    set_target_properties(dak_rcc_event_journal PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    set(DAK_RCC_JOURNAL_TARGET dak_rcc_event_journal)
endif()

add_library(dak_rcc_core STATIC
    src/runtime_capability_completion.c
    include/duck/runtime_capability_completion.h
)
target_include_directories(dak_rcc_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../foundation"
)
target_link_libraries(dak_rcc_core PUBLIC ${DAK_RCC_JOURNAL_TARGET})
set_target_properties(dak_rcc_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_rcc_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_rcc_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(dak_rcc_module_worker
        worker/rcc_module_worker.c
        include/duck/rcc_module_api.h
    )
    target_include_directories(dak_rcc_module_worker PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_link_libraries(dak_rcc_module_worker PRIVATE ${CMAKE_DL_LIBS})
    set_target_properties(dak_rcc_module_worker PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_rcc_module_worker PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_rcc_module_worker PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    install(TARGETS dak_rcc_module_worker RUNTIME DESTINATION libexec/duck)
endif()

if(BUILD_TESTING)
    add_executable(dak_rcc_native_tests
        tests/test_runtime_capability_completion.c
    )
    target_link_libraries(dak_rcc_native_tests PRIVATE dak_rcc_core)
    set_target_properties(dak_rcc_native_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_rcc_native_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_rcc_native_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-rcc-native-core COMMAND dak_rcc_native_tests)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME dak-rcc-sandbox-policy
            COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/tools/test_rcc_sandbox_compile.py"
        )
        add_test(
            NAME dak-rcc-module-supervisor-policy
            COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/tools/test_rcc_module_supervisor.py"
        )
        add_test(
            NAME dak-rcc-contract-codegen-policy
            COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/tools/test_rcc_contract_codegen.py"
        )
    endif()
endif()
