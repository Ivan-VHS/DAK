add_library(dak_nvme_controller STATIC
    nvme_controller.c
    nvme_controller.h
)

target_include_directories(dak_nvme_controller PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(dak_nvme_controller PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_nvme_controller PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_nvme_controller PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_nvme_controller_tests tests/test_nvme_controller.c)
    target_link_libraries(dak_nvme_controller_tests PRIVATE dak_nvme_controller)
    set_target_properties(dak_nvme_controller_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_nvme_controller_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_nvme_controller_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_nvme_controller_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_nvme_controller_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-nvme-controller-contracts COMMAND dak_nvme_controller_tests)
endif()