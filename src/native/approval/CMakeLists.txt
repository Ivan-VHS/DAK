add_library(dak_approval_money STATIC money.c)
target_include_directories(dak_approval_money PUBLIC ${PROJECT_SOURCE_DIR}/include)
set_target_properties(dak_approval_money PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_approval_money PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_approval_money PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_approval_money_tests tests/test_money.c)
    target_link_libraries(dak_approval_money_tests PRIVATE dak_approval_money)
    set_target_properties(dak_approval_money_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_approval_money_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_approval_money_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-fintech-money-contracts COMMAND dak_approval_money_tests)
endif()

install(TARGETS dak_approval_money ARCHIVE DESTINATION lib)
install(FILES ${PROJECT_SOURCE_DIR}/include/dak/approval/money.h
    DESTINATION include/dak/approval
)
