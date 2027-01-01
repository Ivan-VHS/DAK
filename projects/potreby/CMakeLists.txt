include(GNUInstallDirs)

add_library(dak_potreby_combat STATIC
    src/combat.c
    src/replay.c
    src/round_director.c
    src/tactical_cells.c
    src/hyr_ai.c
    vendor/hope_you_rise/src/hope_you_rise_combat.c
    include/potreby/combat.h
    include/potreby/replay.h
    include/potreby/round_director.h
    include/potreby/tactical_cells.h
    include/potreby/hyr_ai.h
    vendor/hope_you_rise/include/reaper/hope_you_rise_combat.h
)
target_include_directories(dak_potreby_combat
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/include
)
target_link_libraries(dak_potreby_combat PUBLIC dak_game_engine)
set_target_properties(dak_potreby_combat PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_potreby_combat PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_potreby_combat PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_potreby_combat PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_potreby_combat INTERFACE -fsanitize=address,undefined)
endif()

add_library(dak_potreby_hyr_engine STATIC
    src/hyr_engine.c
    src/visual_contract.c
    include/potreby/visual_contract.h
    vendor/hope_you_rise/hyr/hyr.c
    vendor/hope_you_rise/hyr/render.c
    vendor/hope_you_rise/hyr/audio.c
    vendor/hope_you_rise/presentation/hope_you_rise_presentation.c
    include/potreby/hyr_engine.h
    vendor/hope_you_rise/include/hyr/hyr.h
    vendor/hope_you_rise/include/hyr/audio.h
    vendor/hope_you_rise/include/reaper/hope_you_rise_presentation.h
)
target_include_directories(dak_potreby_hyr_presentation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    "${POTREBY_HYR_V1_ROOT}/include"
)
# Expose the canonical Reaper/HYR audio runtime and DAK callback bridge to game hosts.
if(TARGET dak_hyr_audio_host)
    target_link_libraries(dak_potreby_hyr_engine PUBLIC dak_hyr_audio_host)
endif()
set_target_properties(dak_potreby_hyr_engine PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/visual/standard.v2.json" POTREBY_VISUAL_STANDARD_JSON)
string(JSON POTREBY_VISUAL_RULE_COUNT ERROR_VARIABLE POTREBY_VISUAL_RULE_ERROR
    GET "${POTREBY_VISUAL_STANDARD_JSON}" total_rules)
string(JSON POTREBY_VISUAL_LOGIC_HZ ERROR_VARIABLE POTREBY_VISUAL_LOGIC_ERROR
    GET "${POTREBY_VISUAL_STANDARD_JSON}" global_invariants logic_fps)
string(JSON POTREBY_VISUAL_PIVOT ERROR_VARIABLE POTREBY_VISUAL_PIVOT_ERROR
    GET "${POTREBY_VISUAL_STANDARD_JSON}" global_invariants pivot)
if(POTREBY_VISUAL_RULE_ERROR OR POTREBY_VISUAL_LOGIC_ERROR OR POTREBY_VISUAL_PIVOT_ERROR OR
   NOT POTREBY_VISUAL_RULE_COUNT STREQUAL "100" OR
   NOT POTREBY_VISUAL_LOGIC_HZ STREQUAL "60" OR
   NOT POTREBY_VISUAL_PIVOT STREQUAL "feet_center")
    message(FATAL_ERROR "Potreby 100-rule visual registry v2 is invalid")
endif()
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/hope-you-rise-adapter.v1.json" POTREBY_HYR_PROFILE_JSON)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/schemas/hope-you-rise-adapter.v1.schema.json" POTREBY_HYR_SCHEMA_JSON)
string(JSON POTREBY_HYR_PROFILE_ID ERROR_VARIABLE POTREBY_HYR_PROFILE_ERROR
    GET "${POTREBY_HYR_PROFILE_JSON}" schema)
string(JSON POTREBY_HYR_SCHEMA_DRAFT ERROR_VARIABLE POTREBY_HYR_SCHEMA_ERROR
    GET "${POTREBY_HYR_SCHEMA_JSON}" "$schema")
if(POTREBY_HYR_PROFILE_ERROR OR POTREBY_HYR_SCHEMA_ERROR OR
   NOT POTREBY_HYR_PROFILE_ID STREQUAL "potreby.hope-you-rise-adapter.v1" OR
   NOT POTREBY_HYR_SCHEMA_DRAFT STREQUAL "https://json-schema.org/draft/2020-12/schema")
    message(FATAL_ERROR "Potreby HopeYouRise profile/schema JSON contract is invalid")
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/fighter-presentation.v1.json" POTREBY_FIGHTER_PRESENTATION_JSON)
string(JSON POTREBY_FIGHTER_PRESENTATION_SCHEMA ERROR_VARIABLE POTREBY_FIGHTER_PRESENTATION_SCHEMA_ERROR
    GET "${POTREBY_FIGHTER_PRESENTATION_JSON}" schema)
string(JSON POTREBY_FIGHTER_PRESENTATION_COUNT ERROR_VARIABLE POTREBY_FIGHTER_PRESENTATION_COUNT_ERROR
    LENGTH "${POTREBY_FIGHTER_PRESENTATION_JSON}" fighters)
if(POTREBY_FIGHTER_PRESENTATION_SCHEMA_ERROR OR POTREBY_FIGHTER_PRESENTATION_COUNT_ERROR OR
   NOT POTREBY_FIGHTER_PRESENTATION_SCHEMA STREQUAL "potreby.fighter-presentation.v1" OR
   NOT POTREBY_FIGHTER_PRESENTATION_COUNT EQUAL 15)
    message(FATAL_ERROR "Potreby fighter presentation profile must declare exactly 15 fighters")
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/assets/assets.v1.json" POTREBY_ASSET_MANIFEST_JSON)
string(JSON POTREBY_ASSET_PRESENTATION_PROFILE ERROR_VARIABLE POTREBY_ASSET_PROFILE_ERROR
    GET "${POTREBY_ASSET_MANIFEST_JSON}" presentation_profile)
string(JSON POTREBY_ASSET_SPRITE_COUNT ERROR_VARIABLE POTREBY_ASSET_SPRITE_ERROR
    LENGTH "${POTREBY_ASSET_MANIFEST_JSON}" sprites)
string(JSON POTREBY_ASSET_PALETTE_COUNT ERROR_VARIABLE POTREBY_ASSET_PALETTE_ERROR
    LENGTH "${POTREBY_ASSET_MANIFEST_JSON}" palettes)
if(POTREBY_ASSET_PROFILE_ERROR OR POTREBY_ASSET_SPRITE_ERROR OR POTREBY_ASSET_PALETTE_ERROR OR
   NOT POTREBY_ASSET_PRESENTATION_PROFILE STREQUAL "data/fighter-presentation.v1.json" OR
   NOT POTREBY_ASSET_SPRITE_COUNT EQUAL 15 OR NOT POTREBY_ASSET_PALETTE_COUNT EQUAL 15)
    message(FATAL_ERROR "Potreby asset manifest must bind 15 sprite and palette records to the presentation profile")
endif()
if(MSVC)
    target_compile_options(dak_potreby_hyr_presentation PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_potreby_hyr_presentation PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_potreby_hyr_engine PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_potreby_hyr_engine INTERFACE -fsanitize=address,undefined)
endif()

if(POTREBY_BUILD_NATIVE)
    find_package(Qt6 6.4 COMPONENTS Widgets Multimedia REQUIRED)
    add_executable(potreby_native
        host/qt/hyr_main.cpp
        host/qt/potreby_audio_system.cpp
        host/qt/potreby_audio_system.h
    )
    target_link_libraries(potreby_native PRIVATE
        Qt6::Widgets
        dak_potreby_combat
        dak_potreby_hyr_engine
        dak_game_audio
    )
    target_compile_definitions(potreby_native PRIVATE
        POTREBY_AUDIO_BUILD_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/assets/audio\"
        POTREBY_AUDIO_INSTALL_DIR=\"${CMAKE_INSTALL_FULL_DATADIR}/potreby/audio\"
    )
    if(TARGET Qt6::Multimedia)
        target_sources(potreby_native PRIVATE
            host/qt/potreby_audio_output.cpp
            host/qt/potreby_audio_output.hpp
        )
        target_include_directories(potreby_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
        target_link_libraries(potreby_native PRIVATE dak_game_audio Qt6::Multimedia)
        target_compile_definitions(potreby_native PRIVATE
            POTREBY_HAS_MULTIMEDIA=1
            POTREBY_AUDIO_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/audio"
        )
    else()
        message(STATUS "Qt 6 Multimedia not found; Potreby remains playable without audio output.")
    endif()
    target_compile_features(potreby_native PRIVATE cxx_std_17)
    target_compile_definitions(potreby_native PRIVATE
        POTREBY_AUDIO_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/voices")
    if(MSVC)
        target_compile_options(potreby_native PRIVATE /W4 /permissive-)
    else()
        target_compile_options(potreby_native PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    install(TARGETS potreby_native RUNTIME DESTINATION bin)
    set(POTREBY_PACKAGE_NATIVE_ARGS "-DNATIVE_EXECUTABLE=$<TARGET_FILE:potreby_native>")
    if(BUILD_TESTING)
        add_test(NAME potreby-native-smoke COMMAND potreby_native --self-test)
        set_tests_properties(potreby-native-smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME potreby-martial-arts-profile
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/validate_martial_arts_motion.py)
    add_test(NAME potreby-fighter-visual-identity
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/validate_fighter_visual_identity.py)
endif()

if(BUILD_TESTING)
    find_package(Python3 3.8 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/music/ost_01_iron_crown.wav")
        add_test(NAME potreby-audio-assets COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/potreby_audio_assets_test.py)
        set_tests_properties(potreby-audio-assets PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif()
    add_executable(dak_potreby_combat_tests tests/test_combat.c)
    target_link_libraries(dak_potreby_combat_tests PRIVATE dak_potreby_combat)
    set_target_properties(dak_potreby_combat_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_combat_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_potreby_combat_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_combat_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_combat_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-combat COMMAND dak_potreby_combat_tests)

    add_executable(dak_potreby_tactical_cells_tests tests/test_tactical_cells.c)
    target_link_libraries(dak_potreby_tactical_cells_tests PRIVATE dak_potreby_combat)
    set_target_properties(dak_potreby_tactical_cells_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_tactical_cells_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_potreby_tactical_cells_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_tactical_cells_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_tactical_cells_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-tactical-cells COMMAND dak_potreby_tactical_cells_tests)

    add_executable(dak_potreby_round_director_tests tests/test_round_director.c)
    target_link_libraries(dak_potreby_round_director_tests PRIVATE dak_potreby_combat)
    set_target_properties(dak_potreby_round_director_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_round_director_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_potreby_round_director_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_round_director_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_round_director_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-round-director COMMAND dak_potreby_round_director_tests)

    add_executable(dak_potreby_hyr_ai_tests tests/test_hyr_ai.c)
    target_link_libraries(dak_potreby_hyr_ai_tests PRIVATE dak_potreby_combat)
    set_target_properties(dak_potreby_hyr_ai_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_hyr_ai_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_potreby_hyr_ai_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_hyr_ai_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_hyr_ai_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-hyr-ai COMMAND dak_potreby_hyr_ai_tests)

    add_executable(dak_potreby_hyr_engine_tests tests/test_hyr_engine.c)
    target_link_libraries(dak_potreby_hyr_engine_tests PRIVATE
        dak_potreby_combat dak_potreby_hyr_engine)
    set_target_properties(dak_potreby_hyr_engine_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_hyr_engine_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_potreby_hyr_engine_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_hyr_engine_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_hyr_engine_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-hyr-engine COMMAND dak_potreby_hyr_engine_tests)

    add_executable(dak_potreby_visual_contract_tests tests/test_visual_contract.c)
    target_link_libraries(dak_potreby_visual_contract_tests PRIVATE dak_potreby_hyr_engine)
    set_target_properties(dak_potreby_visual_contract_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_visual_contract_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_potreby_visual_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_visual_contract_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_visual_contract_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-visual-contract COMMAND dak_potreby_visual_contract_tests)
endif()

set(POTREBY_PACKAGE_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/packages" CACHE PATH "Potreby package output directory")
set(POTREBY_NATIVE_PACKAGE_ARGS)
if(POTREBY_BUILD_NATIVE)
    list(APPEND POTREBY_NATIVE_PACKAGE_ARGS "-DNATIVE_EXECUTABLE=$<TARGET_FILE:potreby_native>")
endif()
add_custom_target(potreby-package
    COMMAND ${CMAKE_COMMAND}
        -DLIBRARY=$<TARGET_FILE:dak_potreby_combat>
        -DHYR_ENGINE_LIBRARY=$<TARGET_FILE:dak_potreby_hyr_engine>
        -DGDD_LIBRARY=$<TARGET_FILE:potreby_gdd_combat>
        -DASSET_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/assets.v1.schema.json
        -DARSENAL_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/arsenal.v1.json
        -DARSENAL_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/arsenal.v1.schema.json
        -DFIGHTER_PRESENTATION_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/fighter-presentation.v1.json
        -DFIGHTER_ATLAS_DIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters
        ${POTREBY_PACKAGE_NATIVE_ARGS}
        -DSTAGING_DIR=${CMAKE_CURRENT_BINARY_DIR}/package-staging
        -DOUTPUT_DIR=${POTREBY_PACKAGE_OUTPUT_DIR}
        -DPROJECT_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/project.json
        -DAPP_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/os/app.manifest.v1.json
        -DASSET_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/assets/assets.v1.json
        -DVISUAL_STANDARD=${CMAKE_CURRENT_SOURCE_DIR}/visual/standard.v2.json
        -DROSTER=${CMAKE_CURRENT_SOURCE_DIR}/data/fighters.v1.json
        -DMARTIAL_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/martial-arts-motion.v1.json
        -DMARTIAL_PROFILE_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/martial-arts-motion.v1.schema.json
        -DVISUAL_IDENTITY=${CMAKE_CURRENT_SOURCE_DIR}/data/fighter-visual-identity.v1.json
        -DVISUAL_IDENTITY_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/fighter-visual-identity.v1.schema.json
        -DROUND_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.json
        -DROUND_PROFILE_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.schema.json
        -DHYR_ADAPTER_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/hope-you-rise-adapter.v1.json
        -DHYR_ADAPTER_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/hope-you-rise-adapter.v1.schema.json
        -DAUDIO_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/audio.v1.json
        -DVOICE_BANK=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/voice-bank.v1.json
        -DEFFECT_BANK=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/effect-bank.v1.json
        -DHYR_LICENSE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/LICENSE
        -DHYR_PROVENANCE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/PROVENANCE.md
        -DAUDIO_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/audio-runtime.v1.json
        -DAUDIO_BANK=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/banks/voice-bank.v1.json
        -DAUDIO_DIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/package.cmake
    DEPENDS dak_potreby_combat dak_potreby_hyr_engine potreby_gdd_combat
    VERBATIM
)
if(POTREBY_BUILD_NATIVE)
    add_dependencies(potreby-package potreby_native)
endif()
install(TARGETS dak_potreby_combat dak_potreby_hyr_engine ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY gdd-core/include/ DESTINATION include)
install(DIRECTORY vendor/hope_you_rise/include/hyr DESTINATION include)
install(DIRECTORY vendor/hope_you_rise/include/reaper DESTINATION include)
install(FILES os/app.manifest.v1.json assets/assets.v1.json data/fighters.v1.json
    data/procedural-rounds.v1.json data/procedural-rounds.v1.schema.json
    data/hope-you-rise-adapter.v1.json schemas/hope-you-rise-adapter.v1.schema.json
    data/audio.v1.json
    DESTINATION share/potreby)
install(DIRECTORY assets/audio/ DESTINATION ${CMAKE_INSTALL_DATADIR}/potreby/audio)
install(FILES vendor/hope_you_rise/LICENSE vendor/hope_you_rise/PROVENANCE.md
    DESTINATION share/potreby/third_party/hope_you_rise)
