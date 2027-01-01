cmake_minimum_required(VERSION 3.20)

project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)

option(POTREBY_BUILD_REFERENCE_CORE
       "Build the deterministic reference combat library and acceptance tests" ON)
option(POTREBY_BUILD_TOOLS
       "Build replay verification/export and headless tournament tools" ON)

# Exactly one default product target: the native tactical fighting game.
add_subdirectory(02-Current-Source/v0.4.0)

if(POTREBY_BUILD_REFERENCE_CORE)
    add_library(potreby_reference_core STATIC
        src/combat_simulation.cpp
        src/presentation.cpp
        src/replay.cpp
    )
    target_include_directories(potreby_reference_core
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(potreby_reference_core PUBLIC cxx_std_20)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby_reference_core PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()

    if(POTREBY_BUILD_TOOLS)
        add_executable(potreby_replay_smoke src/replay_smoke.cpp)
        target_link_libraries(potreby_replay_smoke PRIVATE potreby_reference_core)

        add_executable(verify_replay src/replay_verify.cpp)
        target_link_libraries(verify_replay PRIVATE potreby_reference_core)

        add_executable(potreby_replay_diff tools/replay_diff.cpp)
        target_link_libraries(potreby_replay_diff PRIVATE potreby_reference_core)

        add_executable(potreby_replay_to_json tools/replay_to_json.cpp)
        target_link_libraries(potreby_replay_to_json PRIVATE potreby_reference_core)

        add_executable(potreby_tournament tools/tournament_runner.cpp)
        target_link_libraries(potreby_tournament PRIVATE potreby_reference_core)
    endif()

    if(BUILD_TESTING)
        add_executable(potreby_combat_tests tests/combat_tests.cpp)
        target_link_libraries(potreby_combat_tests PRIVATE potreby_reference_core)
        add_test(NAME potreby.reference.combat COMMAND potreby_combat_tests)

        add_executable(potreby_runtime_tests tests/runtime_tests.cpp)
        target_link_libraries(potreby_runtime_tests PRIVATE potreby_reference_core)
        add_test(NAME potreby.reference.runtime COMMAND potreby_runtime_tests)

        add_executable(potreby_replay_tests tests/replay_tests.cpp)
        target_link_libraries(potreby_replay_tests PRIVATE potreby_reference_core)
        add_test(NAME potreby.reference.replay-contract COMMAND potreby_replay_tests)

        if(POTREBY_BUILD_TOOLS)
            set(POTREBY_REPLAY_FIXTURE "${CMAKE_CURRENT_BINARY_DIR}/potreby-reference-smoke.rply")
            set(POTREBY_REPLAY_JSON "${CMAKE_CURRENT_BINARY_DIR}/potreby-reference-smoke.json")

            add_test(NAME potreby.reference.replay-record
                     COMMAND potreby_replay_smoke "${POTREBY_REPLAY_FIXTURE}")
            add_test(NAME potreby.reference.replay-verify
                     COMMAND verify_replay "${POTREBY_REPLAY_FIXTURE}")
            add_test(NAME potreby.reference.replay-json
                     COMMAND potreby_replay_to_json
                             "${POTREBY_REPLAY_FIXTURE}" "${POTREBY_REPLAY_JSON}")
            add_test(NAME potreby.reference.replay-diff
                     COMMAND potreby_replay_diff
                             "${POTREBY_REPLAY_FIXTURE}" "${POTREBY_REPLAY_FIXTURE}")
            add_test(NAME potreby.reference.tournament-smoke
                     COMMAND potreby_tournament
                             --matches 100 --seed 424242 --max-ticks 900)

            set_tests_properties(
                potreby.reference.replay-verify
                potreby.reference.replay-json
                potreby.reference.replay-diff
                PROPERTIES DEPENDS potreby.reference.replay-record)
        endif()
    endif()
endif()

# The release preflight uses only the Python standard library. Keep it in CTest
# so local, CI and release builds exercise the same archive contract.
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME potreby.release-preflight
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/test_release_preflight.py"
        )
    endif()
endif()

# CPack installs only the active native game; reference tools stay development-only.
set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native tactical fighting game")
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_GENERATOR "TGZ")
include(CPack)
