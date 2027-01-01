add_library(dak_input_stack STATIC
    ${PROJECT_SOURCE_DIR}/foundation/desktop_input.c
    ${PROJECT_SOURCE_DIR}/src/input/hid.c
    ${PROJECT_SOURCE_DIR}/src/input/bluetooth.c
    ${PROJECT_SOURCE_DIR}/foundation/desktop_input.h
    ${PROJECT_SOURCE_DIR}/include/dak/input/hid.h
    ${PROJECT_SOURCE_DIR}/include/dak/input/bluetooth.h
)
target_include_directories(dak_input_stack PUBLIC
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/foundation
)
set_target_properties(dak_input_stack PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_input_stack PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_input_stack PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

install(TARGETS dak_input_stack ARCHIVE DESTINATION lib)
install(FILES
    ${PROJECT_SOURCE_DIR}/include/dak/input/hid.h
    ${PROJECT_SOURCE_DIR}/include/dak/input/bluetooth.h
    ${PROJECT_SOURCE_DIR}/foundation/desktop_input.h
    DESTINATION include/dak/input
)
