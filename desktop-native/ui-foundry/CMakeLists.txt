cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(DAKUIFoundry LANGUAGES C CXX)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dak-ui-foundry-layout STATIC
    src/ui_foundry_layout.c
    include/dak/ui_foundry_layout.h
)
target_include_directories(dak-ui-foundry-layout PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
if(UNIX)
    target_link_libraries(dak-ui-foundry-layout PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak-ui-foundry-layout PRIVATE /W4)
else()
    target_compile_options(dak-ui-foundry-layout PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(dak-ui-foundry-layout-tests tests/test_layout.c)
    target_link_libraries(dak-ui-foundry-layout-tests PRIVATE dak-ui-foundry-layout)
    if(MSVC)
        target_compile_options(dak-ui-foundry-layout-tests PRIVATE /W4)
    else()
        target_compile_options(dak-ui-foundry-layout-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-ui-foundry-layout COMMAND dak-ui-foundry-layout-tests)
endif()

option(DAK_BUILD_UI_FOUNDRY_STUDIO "Build the optional Qt Quick native scene studio" ON)
if(DAK_BUILD_UI_FOUNDRY_STUDIO)
    find_package(Qt6 6.4 QUIET COMPONENTS Core Gui Qml Quick QuickControls2 QuickShapes)
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        qt_add_executable(dak-ui-foundry-studio
            src/main.cpp
            src/foundry_layout_engine.cpp
            src/foundry_layout_engine.hpp
            src/native_mora_theme.cpp
            src/native_mora_theme.hpp
            ../../foundation/mora_visual_profile.c
            ../../foundation/mora_visual_profile.h
        )
        qt_add_resources(dak-ui-foundry-studio dak-ui-foundry-qml
            PREFIX "/"
            FILES
                qml/Main.qml
                qml/components/MaterialSurface.qml
                qml/components/DepthCard.qml
                qml/components/FoldSurface.qml
                qml/components/PrismButton.qml
                qml/components/ScenePill.qml
                qml/components/Theme.qml
        )
        target_link_libraries(dak-ui-foundry-studio PRIVATE
            dak-ui-foundry-layout
            Qt6::Core
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::QuickShapes
        )
        target_include_directories(dak-ui-foundry-studio PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
        if(MSVC)
            target_compile_options(dak-ui-foundry-studio PRIVATE /W4 /permissive- /EHsc)
        else()
            target_compile_options(dak-ui-foundry-studio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        if(BUILD_TESTING)
            add_executable(dak-ui-foundry-theme-tests
                tests/test_native_mora_theme.cpp
                src/native_mora_theme.cpp
                src/native_mora_theme.hpp
                ../../foundation/mora_visual_profile.c
                ../../foundation/mora_visual_profile.h
            )
            target_link_libraries(dak-ui-foundry-theme-tests PRIVATE Qt6::Core Qt6::Gui)
            target_include_directories(dak-ui-foundry-theme-tests PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
                "${CMAKE_CURRENT_SOURCE_DIR}/../../foundation"
            )
            if(MSVC)
                target_compile_options(dak-ui-foundry-theme-tests PRIVATE /W4 /permissive- /EHsc)
            else()
                target_compile_options(dak-ui-foundry-theme-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
            endif()
            add_test(NAME dak-ui-foundry-native-mora-theme COMMAND dak-ui-foundry-theme-tests)
        endif()

        install(TARGETS dak-ui-foundry-studio RUNTIME DESTINATION release/bin)
    else()
        message(STATUS "DAK UI Foundry: Qt Quick + Quick Controls + Quick Shapes not found; building the portable C11 layout core only.")
    endif()
endif()


# Bounded, deterministic FrameForge timeline/keyframe evaluator.
add_library(dak-frameforge-core STATIC
    src/frameforge.c
    include/dak/frameforge.h
)
target_include_directories(dak-frameforge-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak-frameforge-core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(dak-frameforge-core PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak-frameforge-core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-frameforge-core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(dak-frameforge-core-tests tests/test_frameforge.c)
    target_link_libraries(dak-frameforge-core-tests PRIVATE dak-frameforge-core)
    if(MSVC)
        target_compile_options(dak-frameforge-core-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(dak-frameforge-core-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME frameforge-core-validation COMMAND dak-frameforge-core-tests)
endif()

option(DAK_BUILD_FRAMEFORGE_STUDIO "Build the optional Qt FrameForge animation editor" ON)
if(DAK_BUILD_FRAMEFORGE_STUDIO)
    find_package(Qt6 6.4 QUIET COMPONENTS Widgets Concurrent)
    if(Qt6_FOUND)
        add_executable(dak-frameforge-studio
            src/frameforge_studio.cpp
        )
        set_target_properties(dak-frameforge-studio PROPERTIES
            CXX_STANDARD 20
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        target_include_directories(dak-frameforge-studio PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
        target_link_libraries(dak-frameforge-studio PRIVATE
            dak-frameforge-core
            Qt6::Widgets
            Qt6::Concurrent
        )
        if(MSVC)
            target_compile_options(dak-frameforge-studio PRIVATE /W4 /permissive- /EHsc)
        else()
            target_compile_options(dak-frameforge-studio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        install(TARGETS dak-frameforge-studio RUNTIME DESTINATION release/bin)
    else()
        message(STATUS "FrameForge Studio: Qt 6 Widgets/Concurrent not found; the C11 core remains available.")
    endif()
endif()

install(TARGETS dak-frameforge-core ARCHIVE DESTINATION release/lib)
install(FILES include/dak/frameforge.h DESTINATION release/include/dak)

install(TARGETS dak-ui-foundry-layout ARCHIVE DESTINATION release/lib)
install(FILES include/dak/ui_foundry_layout.h DESTINATION release/include/dak)


option(DAK_BUILD_UI_SPATIAL_PREVIEW "Build the optional real Qt Quick 3D material lab" ON)
if(DAK_BUILD_UI_SPATIAL_PREVIEW)
    # Keep Quick 3D optional: the existing Quick UI Foundry must remain buildable
    # on machines where the graphics add-on is not installed.
    find_package(Qt6 6.4 QUIET COMPONENTS Core Gui Qml Quick QuickControls2 Quick3D Quick3DHelpers)
    if(TARGET Qt6::Quick3D AND TARGET Qt6::Quick3DHelpers AND TARGET Qt6::QuickControls2)
        qt_add_executable(dak-ui-spatial-preview
            src/spatial_preview_main.cpp
        )
        qt_add_resources(dak-ui-spatial-preview dak-ui-spatial-preview-qml
            PREFIX "/spatial"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}/qml/spatial"
            FILES
                qml/spatial/SpatialPreview.qml
        )
        target_link_libraries(dak-ui-spatial-preview PRIVATE
            Qt6::Core
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::Quick3D
            Qt6::Quick3DHelpers
        )
        if(MSVC)
            target_compile_options(dak-ui-spatial-preview PRIVATE /W4 /permissive- /EHsc)
        else()
            target_compile_options(dak-ui-spatial-preview PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        install(TARGETS dak-ui-spatial-preview RUNTIME DESTINATION release/bin)
    else()
        message(STATUS "DAK Spatial Material Lab: Qt Quick 3D + Helpers not found; optional 3D preview skipped.")
    endif()
endif()

