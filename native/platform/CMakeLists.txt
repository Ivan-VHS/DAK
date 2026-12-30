find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(DUCK_SUBSYSTEM_CATALOG
    "${CMAKE_SOURCE_DIR}/catalogs/duck-subsystem-matrix.v1.json"
)
set(DUCK_SUBSYSTEM_GENERATOR
    "${CMAKE_SOURCE_DIR}/tools/generate_duck_subsystem_catalog.py"
)
set(DUCK_SUBSYSTEM_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(DUCK_SUBSYSTEM_GENERATED_SOURCE
    "${DUCK_SUBSYSTEM_GENERATED_DIR}/duck_subsystem_catalog.generated.c"
)

add_custom_command(
    OUTPUT "${DUCK_SUBSYSTEM_GENERATED_SOURCE}"
    COMMAND "${Python3_EXECUTABLE}"
        "${DUCK_SUBSYSTEM_GENERATOR}"
        --input "${DUCK_SUBSYSTEM_CATALOG}"
        --output "${DUCK_SUBSYSTEM_GENERATED_SOURCE}"
    DEPENDS
        "${DUCK_SUBSYSTEM_CATALOG}"
        "${DUCK_SUBSYSTEM_GENERATOR}"
    COMMENT "Generating the Duck C11 subsystem registry from the canonical matrix"
    VERBATIM
)

add_library(dak_subsystem_registry STATIC
    src/subsystem_registry.c
    "${DUCK_SUBSYSTEM_GENERATED_SOURCE}"
)
target_include_directories(dak_subsystem_registry
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
set_target_properties(dak_subsystem_registry PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_subsystem_registry PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_subsystem_registry PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_subsystem_registry PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_subsystem_registry INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_subsystem_registry_tests tests/test_subsystem_registry.c)
    target_link_libraries(dak_subsystem_registry_tests PRIVATE dak_subsystem_registry)
    if(MSVC)
        target_compile_options(dak_subsystem_registry_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_subsystem_registry_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_subsystem_registry_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_subsystem_registry_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-subsystem-registry-contracts
        COMMAND dak_subsystem_registry_tests
    )
endif()


# Small freestanding-friendly implementation cores with explicit host tests.
function(duck_add_platform_component target source test_source)
    add_library(${target} STATIC ${source})
    target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(${target} INTERFACE -fsanitize=address,undefined)
    endif()

    if(BUILD_TESTING)
        set(test_target "${target}_tests")
        add_executable(${test_target} ${test_source})
        target_link_libraries(${test_target} PRIVATE ${target})
        if(MSVC)
            target_compile_options(${test_target} PRIVATE /W4 /sdl)
        else()
            target_compile_options(${test_target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${test_target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(${test_target} PRIVATE
                -fsanitize=address,undefined
            )
        endif()
        string(REPLACE "_" "-" component_test_name "${target}")
        add_test(NAME "${component_test_name}-contracts" COMMAND "${test_target}")
    endif()
endfunction()

duck_add_platform_component(dak_nvme_queue
    src/nvme_queue.c tests/test_nvme_queue.c)
duck_add_platform_component(dak_font_engine
    src/font_engine.c tests/test_font_engine.c)
duck_add_platform_component(dak_system_monitor
    src/system_monitor.c tests/test_system_monitor.c)
duck_add_platform_component(dak_soft3d
    src/soft3d.c tests/test_soft3d.c)
