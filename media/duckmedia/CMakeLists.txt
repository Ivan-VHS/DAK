# DuckMedia: native headless codec and playback runtime for Duck/DAK.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(DuckMediaNative LANGUAGES C)
    include(CTest)
endif()

set(DUCKMEDIA_SOURCE_ARCHIVE "${CMAKE_CURRENT_SOURCE_DIR}/duckmedia-source.tar.xz")
set(DUCKMEDIA_EXTRACT_DIR "${CMAKE_CURRENT_BINARY_DIR}/duckmedia-source")
set(DUCKMEDIA_EXTRACT_STAMP "${DUCKMEDIA_EXTRACT_DIR}/.duckmedia-extracted")
if(NOT EXISTS "${DUCKMEDIA_SOURCE_ARCHIVE}")
    message(FATAL_ERROR "DuckMedia source archive is missing: ${DUCKMEDIA_SOURCE_ARCHIVE}")
endif()
if(NOT EXISTS "${DUCKMEDIA_EXTRACT_STAMP}" OR
   "${DUCKMEDIA_SOURCE_ARCHIVE}" IS_NEWER_THAN "${DUCKMEDIA_EXTRACT_STAMP}")
    file(REMOVE_RECURSE "${DUCKMEDIA_EXTRACT_DIR}")
    file(MAKE_DIRECTORY "${DUCKMEDIA_EXTRACT_DIR}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E tar xvf "${DUCKMEDIA_SOURCE_ARCHIVE}"
        WORKING_DIRECTORY "${DUCKMEDIA_EXTRACT_DIR}"
        RESULT_VARIABLE DUCKMEDIA_EXTRACT_RESULT
        ERROR_VARIABLE DUCKMEDIA_EXTRACT_ERROR
    )
    if(NOT DUCKMEDIA_EXTRACT_RESULT EQUAL 0)
        message(FATAL_ERROR "DuckMedia extraction failed: ${DUCKMEDIA_EXTRACT_ERROR}")
    endif()
    file(WRITE "${DUCKMEDIA_EXTRACT_STAMP}" "DuckMedia source extracted.\n")
endif()

add_library(dak_duckmedia STATIC "${DUCKMEDIA_EXTRACT_DIR}/src/duckmedia.c")
add_library(duckmedia ALIAS dak_duckmedia)
target_include_directories(dak_duckmedia PUBLIC "${DUCKMEDIA_EXTRACT_DIR}/include")
target_compile_features(dak_duckmedia PUBLIC c_std_11)
set_target_properties(dak_duckmedia PROPERTIES C_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
if(UNIX)
    target_link_libraries(dak_duckmedia PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak_duckmedia PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_duckmedia PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

if(BUILD_TESTING)
    add_executable(dak_duckmedia_tests tests/test_duckmedia.c)
    target_link_libraries(dak_duckmedia_tests PRIVATE dak_duckmedia)
    set_target_properties(dak_duckmedia_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_duckmedia_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_duckmedia_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME duckmedia-native-baseline COMMAND dak_duckmedia_tests)
endif()

install(TARGETS dak_duckmedia ARCHIVE DESTINATION lib)
install(FILES "${DUCKMEDIA_SOURCE_ARCHIVE}" DESTINATION share/duck/media)
