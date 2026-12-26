# Bounded USB descriptor parsing. This validates untrusted USB metadata only;
# controller MMIO, DMA, interrupt handling and transfers remain separate drivers.
add_library(dak_usb_descriptors STATIC
    usb_descriptors.c
    usb_descriptors.h
)

target_include_directories(dak_usb_descriptors PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(dak_usb_descriptors PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_usb_descriptors PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_usb_descriptors PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_usb_descriptor_tests tests/test_usb_descriptors.c)
    target_link_libraries(dak_usb_descriptor_tests PRIVATE dak_usb_descriptors)
    set_target_properties(dak_usb_descriptor_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_usb_descriptor_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_usb_descriptor_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-usb-descriptor-contracts COMMAND dak_usb_descriptor_tests)
endif()
