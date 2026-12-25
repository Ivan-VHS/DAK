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
    vendor/hope_you_rise/hyr/hyr.c
    vendor/hope_you_rise/hyr/render.c
    vendor/hope_you_rise/presentation/hope_you_rise_presentation.c
    include/potreby/hyr_engine.h
    vendor/hope_you_rise/include/hyr/hyr.h
    vendor/hope_you_rise/include/reaper/hope_you_rise_presentation.h
)
target_include_directories(dak_potreby_hyr_engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/include
)
set_target_properties(dak_potreby_hyr_engine PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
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
if(MSVC)
    target_compile_options(dak_potreby_hyr_engine PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_potreby_hyr_engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_potreby_hyr_engine PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_potreby_hyr_engine INTERFACE -fsanitize=address,undefined)
endif()

if(POTREBY_BUILD_NATIVE)
    find_package(Qt6 6.4 COMPONENTS Widgets Multimedia REQUIRED)
    add_executable(potreby_native host/qt/hyr_main.cpp host/qt/potreby_audio.qrc)
    set_target_properties(potreby_native PROPERTIES AUTORCC ON)
    target_link_libraries(potreby_native PRIVATE
        Qt6::Widgets
        Qt6::Multimedia
        dak_potreby_combat
        dak_potreby_hyr_engine
    )
    target_compile_features(potreby_native PRIVATE cxx_std_17)
    if(MSVC)
        target_compile_options(potreby_native PRIVATE /W4 /permissive-)
    else()
        target_compile_options(potreby_native PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    install(TARGETS potreby_native RUNTIME DESTINATION bin)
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

    # SAM frame-input ABI -> DAK-owned input queue contract.
    add_executable(potreby_sam_frame_input_abi_tests
        integration/tests/test_sam_frame_input_v1.c)
    target_include_directories(potreby_sam_frame_input_abi_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/integration)
    target_link_libraries(potreby_sam_frame_input_abi_tests PRIVATE dak_game_engine)
    set_target_properties(potreby_sam_frame_input_abi_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(potreby_sam_frame_input_abi_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(potreby_sam_frame_input_abi_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby_sam_frame_input_abi_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(potreby_sam_frame_input_abi_tests PRIVATE
            -fsanitize=address,undefined)
    endif()
    add_test(NAME potreby-sam-frame-input-abi
        COMMAND potreby_sam_frame_input_abi_tests)
endif()

set(POTREBY_PACKAGE_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/packages" CACHE PATH "Potreby package output directory")
add_custom_target(potreby-package
    COMMAND ${CMAKE_COMMAND}
        -DLIBRARY=$<TARGET_FILE:dak_potreby_combat>
        -DHYR_ENGINE_LIBRARY=$<TARGET_FILE:dak_potreby_hyr_engine>
        -DSTAGING_DIR=${CMAKE_CURRENT_BINARY_DIR}/package-staging
        -DOUTPUT_DIR=${POTREBY_PACKAGE_OUTPUT_DIR}
        -DAPP_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/os/app.manifest.v1.json
        -DASSET_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/assets/assets.v1.json
        -DROSTER=${CMAKE_CURRENT_SOURCE_DIR}/data/fighters.v1.json
        -DROUND_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.json
        -DROUND_PROFILE_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/data/procedural-rounds.v1.schema.json
        -DHYR_ADAPTER_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/hope-you-rise-adapter.v1.json
        -DHYR_ADAPTER_SCHEMA=${CMAKE_CURRENT_SOURCE_DIR}/schemas/hope-you-rise-adapter.v1.schema.json
        -DHYR_LICENSE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/LICENSE
        -DHYR_PROVENANCE=${CMAKE_CURRENT_SOURCE_DIR}/vendor/hope_you_rise/PROVENANCE.md
        -DAUDIO_PROFILE=${CMAKE_CURRENT_SOURCE_DIR}/data/audio.v1.json
        -DAUDIO_BANK=${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/voice-bank.v1.json
        -DFIGHTER_SPRITE_INDEX=${CMAKE_CURRENT_SOURCE_DIR}/data/fighter-sprite-index.v1.json
        -DFIGHTER_ATLAS_1=${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighter-sprite-atlas-1.png
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/package.cmake
    DEPENDS dak_potreby_combat dak_potreby_hyr_engine
    VERBATIM
)
install(TARGETS dak_potreby_combat dak_potreby_hyr_engine ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY vendor/hope_you_rise/include/hyr DESTINATION include)
install(DIRECTORY vendor/hope_you_rise/include/reaper DESTINATION include)
install(FILES os/app.manifest.v1.json assets/assets.v1.json data/fighters.v1.json
    data/procedural-rounds.v1.json data/procedural-rounds.v1.schema.json data/audio.v1.json
    assets/audio/voice-bank.v1.json
    data/hope-you-rise-adapter.v1.json schemas/hope-you-rise-adapter.v1.schema.json
    DESTINATION share/potreby)
install(FILES vendor/hope_you_rise/LICENSE vendor/hope_you_rise/PROVENANCE.md
    DESTINATION share/potreby/third_party/hope_you_rise)

# SAM ABI provenance is retained with the adapter for downstream consumers.
install(FILES integration/sam_frame_input_v1.h
    DESTINATION include/potreby/integration)
install(FILES vendor/sam/ecosystem_frame_input_v1.h
    DESTINATION include/potreby/vendor/sam)
install(FILES vendor/sam/LICENSE
    DESTINATION share/potreby/third_party/sam)

install(FILES data/fighter-sprite-index.v1.json
    DESTINATION share/potreby/assets/fighters)
install(FILES assets/fighters/fighter-sprite-atlas-1.png
    DESTINATION share/potreby/assets/fighters)
