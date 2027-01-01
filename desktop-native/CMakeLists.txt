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
    "${CMAKE_CURRENT_SOURCE_DIR}/../projects/reaper/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../native/reaper/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)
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

add_library(dak-desktop-core STATIC
    src/command_palette_model.cpp
    src/command_palette_model.hpp
    src/application_services.cpp
    src/workspace_capsule.cpp
    src/workspace_capsule.hpp
    src/application_catalog.hpp
    src/application_launcher.hpp
    src/native_hardware.cpp
    src/native_hardware.hpp
    src/device_change_policy.c
    src/device_change_policy.h
)
if(WIN32)
    target_link_libraries(dak-desktop-core PUBLIC
        setupapi newdev cfgmgr32 advapi32 pdh dxgi dinput8 dxguid ole32 uuid propsys
    )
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
        if(NOT EXISTS "${ONNXRUNTIME_INCLUDE_DIR}/dml_provider_factory.h")
            message(FATAL_ERROR "The ONNX Runtime DirectML package does not contain dml_provider_factory.h.")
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


# Shared, bounded C11 policy core for Mora's experimental innovation panels.
add_library(dak-mora-innovation-core STATIC
    ../native/mora/innovation_core.c
    ../native/mora/innovation_core.h
)
target_include_directories(dak-mora-innovation-core PUBLIC ../native/mora)
set_target_properties(dak-mora-innovation-core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak-mora-innovation-core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-mora-innovation-core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak-mora-chrono-vault STATIC
    src/chrono_vault.cpp
    src/chrono_vault.hpp
)
target_include_directories(dak-mora-chrono-vault PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(dak-mora-chrono-vault PUBLIC dak-mora-innovation-core Qt6::Core)

add_library(dak-mora-swarm STATIC
    src/swarm_peer_service.cpp
    src/swarm_peer_service.hpp
)
target_include_directories(dak-mora-swarm PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(dak-mora-swarm PUBLIC Qt6::Core Qt6::Network)
if(MSVC)
    target_compile_options(dak-mora-swarm PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-mora-swarm PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(duckos-desktop WIN32
    src/main.cpp
    src/desktop_palette.c
    src/desktop_palette.h
    src/desktop_window.cpp
    src/desktop_window.hpp
    src/innovation_hub.cpp
    src/innovation_hub.hpp
    src/chrono_vault.hpp
    src/native_apps.cpp
    src/native_apps.hpp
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
    src/command_palette_dialog.cpp
    src/command_palette_dialog.hpp
    src/blackline_shell_pages.cpp
    src/blackline_shell_modules.cpp
    src/blackline_shell_services.cpp
    src/blackline_shell_nexus.cpp
    src/blackline_shell_helpers.hpp
    src/system_atlas_widget.cpp
    src/system_atlas_widget.hpp
    ../foundation/blackline_desktop_profiles.c
)
target_link_libraries(duckos-desktop PRIVATE duckos-desktop-core Qt6::Widgets Qt6::Concurrent)

# Mora is a native user-space launcher, separate from the DuckOS kernel and compositor.
add_executable(mora-native ../mora/native/main.cpp)
target_link_libraries(mora-native PRIVATE Qt6::Widgets)
target_compile_definitions(mora-native PRIVATE
    DAK_MORA_CATALOG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../mora/apps.json"
)
target_include_directories(duckos-desktop PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(duckos-desktop PRIVATE
    DUCKOS_DESKTOP_VERSION="${PROJECT_VERSION}"
    DUCKOS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

if(MSVC)
    target_compile_options(dak-desktop PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-desktop PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

option(DAK_BUILD_BROWSER "Build the standalone Mora Browser when Qt WebEngine is available" ON)
if(DAK_BUILD_BROWSER)
    find_package(Qt6 6.4 QUIET COMPONENTS WebEngineWidgets)
    if(TARGET Qt6::WebEngineWidgets)
        add_executable(dak-browser src/dak_browser.cpp)
        target_link_libraries(dak-browser PRIVATE Qt6::Widgets Qt6::WebEngineWidgets)
        if(WIN32)
            set_target_properties(dak-browser PROPERTIES WIN32_EXECUTABLE TRUE)
        endif()
        if(MSVC)
            target_compile_options(dak-browser PRIVATE /W4 /permissive- /EHsc)
        else()
            target_compile_options(dak-browser PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        message(STATUS "Mora Browser enabled (Qt WebEngine found).")
    else()
        message(STATUS "Mora Browser skipped: install Qt6 WebEngineWidgets to build dak-browser.")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(dak-mora-innovation-core-tests tests/test_mora_innovation_core.c)
    target_link_libraries(dak-mora-innovation-core-tests PRIVATE dak-mora-innovation-core)
    if(MSVC)
        target_compile_options(dak-mora-innovation-core-tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak-mora-innovation-core-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME mora-innovation-core COMMAND dak-mora-innovation-core-tests)

    add_executable(dak-chrono-vault-tests tests/test_chrono_vault.cpp)
    target_link_libraries(dak-chrono-vault-tests PRIVATE dak-mora-chrono-vault Qt6::Core)
    add_test(NAME mora-chrono-vault COMMAND dak-chrono-vault-tests)

    add_executable(dak-mora-swarm-tests tests/test_swarm_peer_service.cpp)
    target_link_libraries(dak-mora-swarm-tests PRIVATE dak-mora-swarm Qt6::Core Qt6::Network)
    add_test(NAME mora-swarm-message-policy COMMAND dak-mora-swarm-tests)

    add_executable(dak-mora-ai-core-tests
        ../native/desktop/compositor/mora_ai.c
        ../native/desktop/compositor/mora_ai_tests.c
    )
    target_include_directories(dak-mora-ai-core-tests PRIVATE ../native/desktop/compositor)
    if(UNIX)
        target_link_libraries(dak-mora-ai-core-tests PRIVATE m)
    endif()
    if(MSVC)
        target_compile_options(dak-mora-ai-core-tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak-mora-ai-core-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME mora-local-ai-model COMMAND dak-mora-ai-core-tests)

    add_executable(dak-mora-spatial-dsp-tests ../projects/ventusample/tests/test_spatial_audio.c)
    target_link_libraries(dak-mora-spatial-dsp-tests PRIVATE ventusample_spatial_audio)
    add_test(NAME mora-spatial-binaural-dsp COMMAND dak-mora-spatial-dsp-tests)

    add_executable(dak-ventusample-spatial-adapter-tests
        ../mobile-dak/native/tests/test_ventusample_adapter.cpp
    )
    target_link_libraries(dak-ventusample-spatial-adapter-tests PRIVATE
        dak_ventusample_adapter dak_continuum_state
    )
    add_test(NAME mora-spatial-audio-continuum-adapter COMMAND dak-ventusample-spatial-adapter-tests)

    add_executable(duckos-desktop-catalog-tests tests/test_application_catalog.cpp)
    target_link_libraries(duckos-desktop-catalog-tests PRIVATE duckos-desktop-core Qt6::Core)
    target_compile_definitions(duckos-desktop-catalog-tests PRIVATE
        DUCKOS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
    )
    add_test(NAME native-game-catalog-contract COMMAND dak-desktop-game-catalog-tests)

    add_executable(dak-desktop-catalog-tests tests/test_application_catalog.cpp)
    target_link_libraries(dak-desktop-catalog-tests PRIVATE dak-desktop-core Qt6::Core)
    target_compile_definitions(dak-desktop-catalog-tests PRIVATE
        DAK_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
    )
    add_test(NAME native-desktop-catalog COMMAND dak-desktop-catalog-tests)

    add_executable(dak-calculator-engine-tests tests/test_calculator_engine.cpp)
    target_link_libraries(dak-calculator-engine-tests PRIVATE dak-calculator-engine)
    add_test(NAME native-engineering-calculator COMMAND dak-calculator-engine-tests)

    add_executable(dak-file-workbench-tests tests/test_file_workbench.cpp)
    target_link_libraries(dak-file-workbench-tests PRIVATE dak-file-workbench Qt6::Core)
    add_test(NAME native-file-workbench-safety COMMAND dak-file-workbench-tests)

    add_executable(dak-device-change-policy-tests tests/test_device_change_policy.c)
    target_link_libraries(dak-device-change-policy-tests PRIVATE duckos-desktop-core)
    add_test(NAME native-device-change-admission COMMAND dak-device-change-policy-tests)

    add_executable(duckos-native-hardware-tests tests/test_native_hardware.cpp)
    target_link_libraries(duckos-native-hardware-tests PRIVATE duckos-desktop-core)
    add_test(NAME native-hardware-adapters COMMAND duckos-native-hardware-tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/models/add_float32.onnx")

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

    add_test(NAME mora-native-catalog-smoke COMMAND mora-native --self-test)
    set_tests_properties(mora-native-catalog-smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 10)

    add_test(NAME native-desktop-smoke
        COMMAND dak-desktop --smoke-test --root "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set_tests_properties(native-desktop-smoke PROPERTIES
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

install(TARGETS duckos-desktop mora-native RUNTIME DESTINATION release/bin)
