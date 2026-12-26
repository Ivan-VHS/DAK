include(CheckLanguage)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
    add_library(dak_mora_session STATIC src/session.cpp)
    target_include_directories(dak_mora_session PUBLIC \${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(dak_mora_session PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mora_session PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_session PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    add_executable(mora-session src/main.cpp)
    target_link_libraries(mora-session PRIVATE dak_mora_session)
    if(BUILD_TESTING)
        add_test(NAME mora-native-session COMMAND mora-session --self-test)
    endif()
endif()
