add_library(dak_potreby_combat STATIC
    src/combat.c
    src/replay.c
    src/round_director.c
    src/hyr_ai.c
    vendor/hope_you_rise/src/hope_you_rise_combat.c
    include/potreby/combat.h
    include/potreby/replay.h
    include/potreby/round_director.h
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
if(UNIX)
    target_link_libraries(dak_potreby_hyr_engine PUBLIC m)
endif()
set_target_properties(dak_potreby_hyr_engine PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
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
    find_package(Qt6 6.4 COMPONENTS Widgets REQUIRED)
    add_executable(potreby_native host/qt/hyr_main.cpp host/qt/potreby_art.qrc)
    set_target_properties(potreby_native PROPERTIES AUTORCC ON)
    target_link_libraries(potreby_native PRIVATE
        Qt6::Widgets
        dak_potreby_combat
        dak_potreby_hyr_engine
        dak_game_audio
    )
    target_compile_definitions(potreby_native PRIVATE
        POTREBY_AUDIO_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/audio"
    )
    if(TARGET Qt6::Multimedia)
        target_link_libraries(potreby_native PRIVATE Qt6::Multimedia)
        target_compile_definitions(potreby_native PRIVATE POTREBY_WITH_QT_MULTIMEDIA=1)
    else()
        target_compile_definitions(potreby_native PRIVATE POTREBY_WITH_QT_MULTIMEDIA=0)
        message(STATUS "Qt Multimedia not found: Potreby music playback is disabled; the game remains playable.")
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

if(BUILD_TESTING)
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


    add_executable(dak_potreby_hyr_presentation_tests tests/test_hyr_presentation_bridge.c)
    target_link_libraries(dak_potreby_hyr_presentation_tests PRIVATE dak_potreby_hyr_presentation)
    set_target_properties(dak_potreby_hyr_presentation_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_hyr_presentation_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_potreby_hyr_presentation_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_hyr_presentation_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_potreby_hyr_presentation_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-hyr-presentation COMMAND dak_potreby_hyr_presentation_tests)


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

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME dak-potreby-fighter-presentation
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_fighter_presentation.py)
    endif()
endif()

# GDD profile is separately tested; C17 combat runtime remains the live authority.
add_subdirectory(gdd-core)

file(GLOB POTREBY_FIGHTER_ATLAS_FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/*.svg")
list(LENGTH POTREBY_FIGHTER_ATLAS_FILES POTREBY_FIGHTER_ATLAS_COUNT)
if(NOT POTREBY_FIGHTER_ATLAS_COUNT EQUAL 15)
    message(FATAL_ERROR "Potreby requires exactly 15 committed fighter SVG atlases")
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/arsenal.v1.json" POTREBY_ARSENAL_JSON)
string(JSON POTREBY_ARSENAL_SCHEMA ERROR_VARIABLE POTREBY_ARSENAL_SCHEMA_ERROR GET "${POTREBY_ARSENAL_JSON}" schema)
string(JSON POTREBY_ARSENAL_TECHNIQUE_COUNT ERROR_VARIABLE POTREBY_ARSENAL_TECHNIQUE_ERROR LENGTH "${POTREBY_ARSENAL_JSON}" techniques)
string(JSON POTREBY_ARSENAL_SOURCE_COUNT ERROR_VARIABLE POTREBY_ARSENAL_SOURCE_ERROR LENGTH "${POTREBY_ARSENAL_JSON}" sources)
string(JSON POTREBY_ARSENAL_FIGHTER_COUNT ERROR_VARIABLE POTREBY_ARSENAL_FIGHTER_ERROR GET "${POTREBY_ARSENAL_JSON}" selectable_fighter_count)
if(POTREBY_ARSENAL_SCHEMA_ERROR OR POTREBY_ARSENAL_TECHNIQUE_ERROR OR POTREBY_ARSENAL_SOURCE_ERROR OR POTREBY_ARSENAL_FIGHTER_ERROR OR
   NOT POTREBY_ARSENAL_SCHEMA STREQUAL "potreby.combat-arsenal.v1" OR
   NOT POTREBY_ARSENAL_TECHNIQUE_COUNT EQUAL 40 OR NOT POTREBY_ARSENAL_SOURCE_COUNT EQUAL 40 OR
   NOT POTREBY_ARSENAL_FIGHTER_COUNT EQUAL 15)
    message(FATAL_ERROR "Potreby 40-technique source catalogue is inconsistent")
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/fighter-presentation.v1.json" POTREBY_FIGHTER_PRESENTATION_JSON)
string(JSON POTREBY_FIGHTER_PRESENTATION_SCHEMA ERROR_VARIABLE POTREBY_FIGHTER_PRESENTATION_SCHEMA_ERROR GET "${POTREBY_FIGHTER_PRESENTATION_JSON}" schema)
string(JSON POTREBY_FIGHTER_PRESENTATION_COUNT ERROR_VARIABLE POTREBY_FIGHTER_PRESENTATION_COUNT_ERROR LENGTH "${POTREBY_FIGHTER_PRESENTATION_JSON}" fighters)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/assets/assets.v1.json" POTREBY_ASSET_MANIFEST_JSON)
string(JSON POTREBY_ASSET_PRESENTATION_PROFILE ERROR_VARIABLE POTREBY_ASSET_PROFILE_ERROR GET "${POTREBY_ASSET_MANIFEST_JSON}" presentation_profile)
string(JSON POTREBY_ASSET_SPRITE_COUNT ERROR_VARIABLE POTREBY_ASSET_SPRITE_ERROR LENGTH "${POTREBY_ASSET_MANIFEST_JSON}" sprites)
string(JSON POTREBY_ASSET_PALETTE_COUNT ERROR_VARIABLE POTREBY_ASSET_PALETTE_ERROR LENGTH "${POTREBY_ASSET_MANIFEST_JSON}" palettes)
if(POTREBY_FIGHTER_PRESENTATION_SCHEMA_ERROR OR POTREBY_FIGHTER_PRESENTATION_COUNT_ERROR OR POTREBY_ASSET_PROFILE_ERROR OR POTREBY_ASSET_SPRITE_ERROR OR POTREBY_ASSET_PALETTE_ERROR OR NOT POTREBY_FIGHTER_PRESENTATION_SCHEMA STREQUAL "potreby.fighter-presentation.v1" OR NOT POTREBY_FIGHTER_PRESENTATION_COUNT EQUAL 15 OR NOT POTREBY_ASSET_PRESENTATION_PROFILE STREQUAL "data/fighter-presentation.v1.json" OR NOT POTREBY_ASSET_SPRITE_COUNT EQUAL 15 OR NOT POTREBY_ASSET_PALETTE_COUNT EQUAL 15)
    message(FATAL_ERROR "Potreby fighter art profile and 15-entry asset manifest are inconsistent")
endif()

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME dak-potreby-fighter-presentation
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_fighter_presentation.py)
    else()
        message(WARNING "Python 3 not found; Potreby fighter presentation test is not registered")
    endif()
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
        -DASSET_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/assets.v1.schema.json
        -DLIBRARY_INDEX=${CMAKE_CURRENT_SOURCE_DIR}/assets/production-library-index.v1.json
        -DLIBRARY_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/assets/production-library-manifest.v1.json
        -DROSTER=${CMAKE_CURRENT_SOURCE_DIR}/data/fighters.v1.json
        -DARENAS=${CMAKE_CURRENT_SOURCE_DIR}/data/arenas.v1.json
        -DROUND_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.json
        -DROUND_PROFILE_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.schema.json
        -DHYR_ADAPTER_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/hope-you-rise-adapter.v1.json
        -DHYR_ADAPTER_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/hope-you-rise-adapter.v1.schema.json
        -DHYR_LICENSE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/LICENSE
        -DHYR_PROVENANCE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/PROVENANCE.md
        -DAUDIO_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/audio.v1.json
        -DAUDIO_BANK=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/voice-bank.v1.json
        -DART_ATLAS=${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighters_atlas.png
        -DART_INDEX=${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighter-art-index.json
        ${POTREBY_NATIVE_PACKAGE_ARGS}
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
install(FILES project.json DESTINATION share/potreby)
install(FILES os/app.manifest.v1.json DESTINATION share/potreby/os)
install(FILES assets/assets.v1.json assets/production-library-index.v1.json
    assets/production-library-manifest.v1.json DESTINATION share/potreby/assets)
install(FILES data/fighters.v1.json data/arenas.v1.json data/procedural-rounds.v1.json
    data/procedural-rounds.v1.schema.json data/audio.v1.json data/hope-you-rise-adapter.v1.json
    DESTINATION share/potreby/data)
install(FILES schemas/assets.v1.schema.json schemas/hope-you-rise-adapter.v1.schema.json
    DESTINATION share/potreby/schemas)
install(FILES assets/audio/voice-bank.v1.json DESTINATION share/potreby/assets/audio)
install(FILES assets/fighters/fighters_atlas.png assets/fighters/fighter-art-index.json
    DESTINATION share/potreby/assets/fighters)
install(FILES vendor/hope_you_rise/LICENSE vendor/hope_you_rise/PROVENANCE.md
    DESTINATION share/potreby/third_party/hope_you_rise)
