cmake_minimum_required(VERSION 3.21)
project(DAKNativeDesktop VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Concurrent Network)
find_package(Qt6 6.4 QUIET COMPONENTS Multimedia)

set(DAK_CONTINUUM_BUILD_TESTS OFF CACHE BOOL "Desktop consumes the shared continuum core" FORCE)
add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../mobile-dak/native"
    "${CMAKE_CURRENT_BINARY_DIR}/dak-continuum"
)

add_library(dak-desktop-repository-path-policy STATIC
    ../foundation/repository_path_policy.c
)
target_include_directories(dak-desktop-repository-path-policy PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)
if(MSVC)
    target_compile_options(dak-desktop-repository-path-policy PRIVATE /W4)
else()
    target_compile_options(dak-desktop-repository-path-policy PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-native-session-contract STATIC
    ../native/desktop/session/native_session_contract.c
    ../native/desktop/session/native_session_contract.h
)
target_include_directories(dak-native-session-contract PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../native/desktop/session"
)
if(MSVC)
    target_compile_options(dak-native-session-contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-native-session-contract PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

add_library(dak-control-center STATIC
    src/control_center_dialog.cpp
    src/control_center_dialog.hpp
)
target_link_libraries(dak-control-center PUBLIC Qt6::Widgets dak-desktop-repository-path-policy)
target_include_directories(dak-control-center PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-control-center PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-control-center PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper-dabi64-host-abi STATIC
    ../native/reaper/src/system.c
    ../native/reaper/src/dabi64_desktop.c
    ../foundation/desktop_ipc.c
    ../foundation/desktop_capability.c
)
target_include_directories(reaper-dabi64-host-abi PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../native/reaper/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)

add_library(dak-desktop-motion STATIC
    ../foundation/dak_desktop_motion.c
    ../foundation/dak_desktop_motion.h
)
target_include_directories(dak-desktop-motion PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../foundation")
if(MSVC)
    target_compile_options(dak-desktop-motion PRIVATE /W4)
else()
    target_compile_options(dak-desktop-motion PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(MSVC)
    target_compile_options(reaper-dabi64-host-abi PRIVATE /W4)
else()
    target_compile_options(reaper-dabi64-host-abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-live-activity-model STATIC
    src/live_activity_model.cpp
    src/live_activity_model.hpp
)
target_include_directories(dak-live-activity-model PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-live-activity-model PRIVATE /W4 /permissive-)
else()
    target_compile_options(dak-live-activity-model PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
add_library(dak-mora-theme-contract STATIC
    ../../config/foundation/mora_theme_contract.c
    ../../config/foundation/mora_theme_contract.h
)
target_include_directories(dak-mora-theme-contract PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../../config/foundation"
)
if(UNIX)
    target_link_libraries(dak-mora-theme-contract PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak-mora-theme-contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-mora-theme-contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
set_target_properties(dak-mora-theme-contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_library(dak-desktop-core STATIC
    src/deployment_center_model.cpp
    src/deployment_center_model.hpp
    src/command_palette_model.cpp
    src/command_palette_model.hpp
    src/application_services.cpp
    src/workspace_capsule.cpp
    src/workspace_capsule.hpp
    src/application_catalog.hpp
    src/application_launcher.cpp
    src/application_launcher.hpp
    src/shell_layout.c
    src/shell_layout.h
    src/native_hardware.cpp
    src/native_hardware.hpp
    src/device_change_policy.c
    ../foundation/desktop_preferences.c
)
target_link_libraries(dak-desktop-core PUBLIC Qt6::Core Qt6::Gui reaper-dabi64-host-abi dak_continuum_state dak_ventusample_adapter)
target_include_directories(dak-desktop-core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../mobile-dak/native/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)
target_link_libraries(dak-desktop-core PUBLIC dak-mora-theme-contract)
if(WIN32)
    target_link_libraries(dak-desktop-core PUBLIC
        setupapi newdev cfgmgr32 advapi32 pdh dxgi dinput8 dxguid ole32 uuid propsys
    )
endif()

add_library(dak-native-ui-contract STATIC src/native_ui_contract.c)
target_include_directories(dak-native-ui-contract PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-native-ui-contract PRIVATE /W4)
else()
    target_compile_options(dak-native-ui-contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

option(DAK_ENABLE_ONNXRUNTIME "Enable local ONNX Runtime inference" OFF)
option(DAK_ENABLE_ONNXRUNTIME_DML "Enable the ONNX Runtime DirectML provider" OFF)
option(DAK_ENABLE_ORT_PLUGIN_EP "Enable ONNX Runtime 1.24+ plugin execution-provider libraries" OFF)
set(ONNXRUNTIME_ROOT "" CACHE PATH "ONNX Runtime SDK root")
set(ONNXRUNTIME_DLL "" CACHE FILEPATH "Optional onnxruntime.dll to copy beside the desktop executable")
set(ONNXRUNTIME_PROVIDER_DIR "" CACHE PATH "Directory containing ONNX Runtime execution-provider and dependency DLLs")

if(DAK_ENABLE_ONNXRUNTIME)
    find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h
        HINTS
            "${ONNXRUNTIME_ROOT}/include"
            "${ONNXRUNTIME_ROOT}/build/native/include"
            "${ONNXRUNTIME_ROOT}/include/onnxruntime/core/session"
        REQUIRED
    )
    find_library(ONNXRUNTIME_LIBRARY NAMES onnxruntime
        HINTS
            "${ONNXRUNTIME_ROOT}/lib"
            "${ONNXRUNTIME_ROOT}/lib/x64"
            "${ONNXRUNTIME_ROOT}/runtimes/win-x64/native"
            "${ONNXRUNTIME_ROOT}/runtimes/linux-x64/native"
            "${ONNXRUNTIME_ROOT}/build/native"
        REQUIRED
    )
    target_include_directories(dak-desktop-core PUBLIC "${ONNXRUNTIME_INCLUDE_DIR}")
    target_link_libraries(dak-desktop-core PUBLIC "${ONNXRUNTIME_LIBRARY}")
    target_compile_definitions(dak-desktop-core PUBLIC DAK_HAS_ONNXRUNTIME=1)

    if(DAK_ENABLE_ONNXRUNTIME_DML)
        if(NOT WIN32)
            message(FATAL_ERROR "DAK_ENABLE_ONNXRUNTIME_DML is Windows-only.")
        endif()
        if(NOT DAK_ENABLE_ORT_PLUGIN_EP)
            message(FATAL_ERROR "The DirectML provider adapter uses the ONNX Runtime 1.24+ execution-provider API; enable DAK_ENABLE_ORT_PLUGIN_EP.")
        endif()
        target_compile_definitions(dak-desktop-core PUBLIC DAK_HAS_ONNXRUNTIME_DML=1)
    endif()

    if(DAK_ENABLE_ORT_PLUGIN_EP)
        file(READ "${ONNXRUNTIME_INCLUDE_DIR}/onnxruntime_cxx_api.h" _ort_cxx_api)
        file(READ "${ONNXRUNTIME_INCLUDE_DIR}/onnxruntime_cxx_inline.h" _ort_cxx_inline)
        if(NOT _ort_cxx_api MATCHES "RegisterExecutionProviderLibrary" AND
           NOT _ort_cxx_inline MATCHES "RegisterExecutionProviderLibrary")
            message(FATAL_ERROR "DAK_ENABLE_ORT_PLUGIN_EP requires ONNX Runtime 1.24 or newer.")
        endif()
        target_compile_definitions(dak-desktop-core PUBLIC DAK_HAS_ORT_PLUGIN_EP=1)
    endif()
elseif(DAK_ENABLE_ONNXRUNTIME_DML OR DAK_ENABLE_ORT_PLUGIN_EP)
    message(FATAL_ERROR "DirectML and plugin EP options require DAK_ENABLE_ONNXRUNTIME=ON.")
endif()
target_include_directories(dak-desktop-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(MSVC)
    target_compile_options(dak-desktop-core PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/W4>
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
    )
else()
    target_compile_options(dak-desktop-core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-calculator-engine STATIC
    src/calculator_engine.cpp
    src/calculator_engine.hpp
)
target_include_directories(dak-calculator-engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(UNIX AND NOT APPLE)
    target_link_libraries(dak-calculator-engine PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak-calculator-engine PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-calculator-engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-repository-path-policy STATIC
    ../foundation/repository_path_policy.c
    ../foundation/repository_path_policy.h
)
target_include_directories(dak-repository-path-policy PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)
if(MSVC)
    target_compile_options(dak-repository-path-policy PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-repository-path-policy PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-file-workbench STATIC
    src/file_workbench.cpp
    src/file_workbench.hpp
)
target_link_libraries(dak-file-workbench PUBLIC Qt6::Widgets)
target_include_directories(dak-file-workbench PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-file-workbench PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-file-workbench PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-game-catalog STATIC
    ../src/game_catalog_contract.c
    ../include/dak/game/catalog_contract.h
)
target_link_libraries(dak-game-catalog PUBLIC Qt6::Core)
target_include_directories(dak-game-catalog PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)

add_library(dak-triad-arcade-rules STATIC
    src/triad_arcade_rules.cpp
    src/triad_arcade_rules.hpp
)
target_include_directories(dak-triad-arcade-rules PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-triad-arcade-rules PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-triad-arcade-rules PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

add_library(dak-crown-four-rules STATIC
    src/crown_four_rules.cpp
    src/crown_four_rules.hpp
)
target_include_directories(dak-crown-four-rules PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(dak-crown-four-rules PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-crown-four-rules PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
set_target_properties(dak-game-catalog PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak-game-catalog PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-game-catalog PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-office-suite STATIC src/office_suite.cpp src/office_suite.hpp)
target_include_directories(dak-office-suite PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(dak-office-suite PUBLIC Qt6::Widgets)

add_executable(dak-desktop WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/desktop_palette.c
    src/desktop_palette.h
    src/desktop_window.cpp
    src/desktop_window.hpp
    src/blackline_shell.cpp
    src/blackline_shell.hpp
    src/blackline_shell_helpers.hpp
    src/blackline_shell_pages.cpp
    src/blackline_shell_modules.cpp
    src/blackline_shell_services.cpp
    src/native_apps.cpp
    src/native_apps.hpp
    src/triad_arcade_window.cpp
    src/triad_arcade_window.hpp
    src/crown_four_rules.hpp
    src/crown_four_window.cpp
    src/crown_four_window.hpp
    src/crown_four_audio.cpp
    src/crown_four_audio.hpp
    src/system_center.cpp
    src/system_center.hpp
    src/native_hardware_panels.cpp
    src/native_hardware_panels.hpp
    src/system_pulse.cpp
    src/system_pulse.hpp
    src/moontreach_pulse_bridge.cpp
    src/moontreach_pulse_bridge.hpp
    src/blackline_shell.cpp
    src/blackline_shell.hpp
    src/blackline_shell_pages.cpp
    src/blackline_shell_modules.cpp
    src/blackline_shell_services.cpp
    src/blackline_shell_helpers.hpp
    ../foundation/blackline_desktop_profiles.c
)
target_link_libraries(dak-desktop PRIVATE dak-desktop-core dak-file-workbench dak-game-catalog dak-office-suite dak-crown-four-rules Qt6::Widgets Qt6::Concurrent)
if(TARGET Qt6::Multimedia)
    target_link_libraries(dak-desktop PRIVATE Qt6::Multimedia)
    target_compile_definitions(dak-desktop PRIVATE DAK_HAS_QT_MULTIMEDIA=1)
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(dak-desktop PRIVATE m)
endif()
target_include_directories(dak-desktop PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../native/desktop/session"
)
target_compile_definitions(dak-desktop PRIVATE
    DAK_DESKTOP_VERSION="${PROJECT_VERSION}"
    DAK_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

if(MSVC)
    target_compile_options(dak-desktop PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-desktop PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

option(DAK_BUILD_BROWSER "Build Glassinecracks when Qt WebEngine is available" ON)
if(DAK_BUILD_BROWSER)
    find_package(Qt6 6.4 QUIET COMPONENTS WebEngineCore WebEngineWidgets)
    if(TARGET Qt6::WebEngineWidgets)
        add_executable(dak-browser
            src/dak_browser.cpp
            src/glassine_privacy_interceptor.cpp
            src/glassine_privacy_interceptor.hpp
        )
        target_link_libraries(dak-browser PRIVATE Qt6::Widgets Qt6::WebEngineWidgets Qt6::WebEngineCore)
        if(WIN32)
            set_target_properties(dak-browser PROPERTIES WIN32_EXECUTABLE TRUE)
        endif()
        if(MSVC)
            target_compile_options(dak-browser PRIVATE /W4 /permissive- /EHsc)
        else()
            target_compile_options(dak-browser PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        install(TARGETS dak-browser RUNTIME DESTINATION release/bin)
        message(STATUS "Glassinecracks enabled (Qt WebEngine found).")
    else()
        message(STATUS "Glassinecracks skipped: install Qt6 WebEngineWidgets to build dak-browser.")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    if(TARGET dak-browser)
        add_test(NAME native-glassinecracks-startup COMMAND dak-browser --smoke-test)
        set_tests_properties(native-glassinecracks-startup PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QTWEBENGINE_DISABLE_SANDBOX=1"
            TIMEOUT 20
        )
    endif()

    add_executable(dak-crown-four-rules-tests tests/test_crown_four_rules.cpp)
    target_link_libraries(dak-crown-four-rules-tests PRIVATE dak-crown-four-rules)
    add_test(NAME native-crown-four-mate-in-four COMMAND dak-crown-four-rules-tests)

    add_executable(dak-desktop-game-catalog-tests tests/test_game_catalog.cpp)
    target_link_libraries(dak-desktop-game-catalog-tests PRIVATE dak-game-catalog Qt6::Core)
    target_compile_definitions(dak-desktop-game-catalog-tests PRIVATE
        DUCKOS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
    )
    add_test(NAME native-game-catalog-contract COMMAND dak-desktop-game-catalog-tests)

    add_executable(dak-office-suite-tests tests/test_office_suite.cpp)
    target_link_libraries(dak-office-suite-tests PRIVATE dak-office-suite Qt6::Core)
    add_test(NAME native-office-suite-local-contract COMMAND dak-office-suite-tests)

    add_executable(dak-desktop-catalog-tests tests/test_application_catalog.cpp)
    target_link_libraries(dak-desktop-catalog-tests PRIVATE dak-desktop-core Qt6::Core)
    target_compile_definitions(dak-desktop-catalog-tests PRIVATE
        DAK_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
    )
    add_test(NAME native-desktop-catalog COMMAND dak-desktop-catalog-tests)

    add_executable(dak-calculator-engine-tests tests/test_calculator_engine.cpp)
    target_link_libraries(dak-calculator-engine-tests PRIVATE dak-calculator-engine)
    add_test(NAME native-engineering-calculator COMMAND dak-calculator-engine-tests)

    add_executable(duckos-desktop-preferences-tests
        tests/test_desktop_preferences.c
        ../foundation/desktop_preferences.c
    )
    target_include_directories(duckos-desktop-preferences-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
    )
    add_test(NAME native-desktop-preferences-contract COMMAND duckos-desktop-preferences-tests)

    add_executable(dak-file-workbench-tests tests/test_file_workbench.cpp)
    target_link_libraries(dak-file-workbench-tests PRIVATE dak-file-workbench Qt6::Core)
    add_test(NAME native-file-workbench-safety COMMAND dak-file-workbench-tests)

    add_executable(dak-native-hardware-tests tests/test_native_hardware.cpp)
    target_link_libraries(dak-native-hardware-tests PRIVATE dak-desktop-core)
    add_test(NAME native-hardware-adapters COMMAND dak-native-hardware-tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/models/add_float32.onnx")

    add_executable(dak-dabi64-hardware-tests tests/test_dabi64_hardware_ops.c)
    target_link_libraries(dak-dabi64-hardware-tests PRIVATE reaper-dabi64-host-abi)
    add_test(NAME native-dabi64-hardware-contract COMMAND dak-dabi64-hardware-tests)

    add_executable(dak-blackline-profile-tests
        tests/test_blackline_desktop_profiles.c
        ../foundation/blackline_desktop_profiles.c
    )
    target_include_directories(dak-blackline-profile-tests PRIVATE ../foundation)
    if(UNIX AND NOT APPLE)
        target_link_libraries(dak-blackline-profile-tests PRIVATE m)
    endif()
    add_test(NAME native-blackline-design-profiles COMMAND dak-blackline-profile-tests)

    add_executable(dak-mora-pulse-tests tests/test_mora_pulse.cpp)
    target_link_libraries(dak-mora-pulse-tests PRIVATE dak-mora-pulse Qt6::Widgets)
    add_test(NAME native-mora-pulse COMMAND dak-mora-pulse-tests)
    set_tests_properties(native-mora-pulse PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 10
    )

    if(WIN32 AND DAK_ENABLE_ONNXRUNTIME)
        if(ONNXRUNTIME_DLL)
            add_custom_command(TARGET dak-native-hardware-tests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${ONNXRUNTIME_DLL}" "$<TARGET_FILE_DIR:dak-native-hardware-tests>"
            )
        endif()
        if(ONNXRUNTIME_PROVIDER_DIR AND IS_DIRECTORY "${ONNXRUNTIME_PROVIDER_DIR}")
            file(GLOB _dak_ort_test_provider_dlls CONFIGURE_DEPENDS "${ONNXRUNTIME_PROVIDER_DIR}/*.dll")
            foreach(_provider_dll IN LISTS _dak_ort_test_provider_dlls)
                add_custom_command(TARGET dak-native-hardware-tests POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_provider_dll}" "$<TARGET_FILE_DIR:dak-native-hardware-tests>"
                )
            endforeach()
        endif()
    endif()

    # These cross-component regression sources are optional while their
    # canonical test implementations are maintained outside this repository.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_desktop_ipc.c")
        add_executable(dak-desktop-ipc-tests ../tests/test_desktop_ipc.c)
        target_link_libraries(dak-desktop-ipc-tests PRIVATE reaper-dabi64-host-abi)
        add_test(NAME native-desktop-ipc-queue COMMAND dak-desktop-ipc-tests)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_desktop_capability.c")
        add_executable(dak-desktop-capability-tests ../tests/test_desktop_capability.c)
        target_link_libraries(dak-desktop-capability-tests PRIVATE reaper-dabi64-host-abi)
        add_test(NAME native-desktop-capability-grants COMMAND dak-desktop-capability-tests)
    endif()
    add_test(NAME native-dak-shell-layout COMMAND dak-shell-layout-tests)

    add_test(NAME native-desktop-control-center-smoke
        COMMAND duckos-desktop --control-center-smoke-test --root "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set_tests_properties(native-desktop-control-center-smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 15
    )

    add_test(NAME mora-native-catalog-smoke COMMAND mora-native --self-test)
    set_tests_properties(mora-native-catalog-smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 10)

    add_test(NAME native-desktop-smoke
        COMMAND dak-desktop --smoke-test --root "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set_tests_properties(native-desktop-smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 15
    )

    add_test(NAME native-desktop-layout
        COMMAND duckos-desktop --verify-shell --root "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set_tests_properties(native-desktop-layout PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 15
    )
endif()

if(UNIX AND NOT APPLE AND DAK_ENABLE_ONNXRUNTIME)
    get_filename_component(_dak_onnxruntime_library_dir "${ONNXRUNTIME_LIBRARY}" DIRECTORY)
    set_property(TARGET duckos-desktop APPEND PROPERTY BUILD_RPATH "${_dak_onnxruntime_library_dir}")
    if(TARGET duckos-native-hardware-tests)
        set_property(TARGET duckos-native-hardware-tests APPEND PROPERTY BUILD_RPATH "${_dak_onnxruntime_library_dir}")
    endif()
endif()

if(WIN32 AND DAK_ENABLE_ONNXRUNTIME)
    if(ONNXRUNTIME_DLL)
        add_custom_command(TARGET dak-desktop POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ONNXRUNTIME_DLL}" "$<TARGET_FILE_DIR:dak-desktop>"
        )
    endif()
    if(ONNXRUNTIME_PROVIDER_DIR AND IS_DIRECTORY "${ONNXRUNTIME_PROVIDER_DIR}")
        file(GLOB _dak_ort_provider_dlls CONFIGURE_DEPENDS "${ONNXRUNTIME_PROVIDER_DIR}/*.dll")
        foreach(_provider_dll IN LISTS _dak_ort_provider_dlls)
            add_custom_command(TARGET dak-desktop POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_provider_dll}" "$<TARGET_FILE_DIR:dak-desktop>"
            )
        endforeach()
    endif()
endif()

install(TARGETS dak-desktop RUNTIME DESTINATION release/bin)


# Optional high-fidelity native scene authoring; separate from the Mora Qt Widgets shell.
add_subdirectory(ui-foundry)
