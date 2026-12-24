add_library(dak_hyr_audio_host STATIC src/hyr_host.c)
target_include_directories(dak_hyr_audio_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(dak_hyr_audio_host PUBLIC hyr)
set_target_properties(dak_hyr_audio_host PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_hyr_audio_host PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_hyr_audio_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(dak_hyr_audio_host_tests tests/test_hyr_host.c)
    target_link_libraries(dak_hyr_audio_host_tests PRIVATE dak_hyr_audio_host)
    set_target_properties(dak_hyr_audio_host_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_hyr_audio_host_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_hyr_audio_host_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME dak-hyr-audio-host COMMAND dak_hyr_audio_host_tests)
endif()

install(TARGETS dak_hyr_audio_host ARCHIVE DESTINATION lib)
install(FILES include/dak/audio/hyr_host.h DESTINATION include/dak/audio)
install(FILES ${CMAKE_SOURCE_DIR}/ecosystem/Reaper/hyr/include/hyr/audio.h DESTINATION include/hyr)
