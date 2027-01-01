add_library(dak_app_install_policy SHARED
    src/app_install_policy.c
    include/dak/app_install_policy.h
)
target_include_directories(dak_app_install_policy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_app_install_policy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_app_install_policy PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_app_install_policy PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(dak_app_install_policy_tests tests/test_app_install_policy.c)
    target_link_libraries(dak_app_install_policy_tests PRIVATE dak_app_install_policy)
    set_target_properties(dak_app_install_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_app_install_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_app_install_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-ivhs-app-install-policy COMMAND dak_app_install_policy_tests)
endif()