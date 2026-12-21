cmake_minimum_required(VERSION 3.21)
project(DuckOSNativeDesktop VERSION 0.1.0 LANGUAGES C CXX)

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

add_library(reaper-dabi64-host-abi STATIC
    ../projects/reaper/src/system.c
    ../projects/reaper/src/dabi64_desktop.c
    ../foundation/desktop_ipc.c
    ../foundation/desktop_capability.c
)
target_include_directories(reaper-dabi64-host-abi PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../projects/reaper/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../foundation"
)
if(MSVC)
    target_compile_options(reaper-dabi64-host-abi PRIVATE /W4)
else()
    target_compile_options(reaper-dabi64-host-abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(duckos-desktop-core STATIC
    src/application_catalog.cpp
    src/application_catalog.hpp
    src/application_launcher.cpp
    src/application_launcher.hpp
    src/native_hardware.cpp
    src/native_hardware.hpp
)
target_link_libraries(duckos-desktop-core PUBLIC Qt6::Core Qt6::Gui reaper-dabi64-host-abi dak_continuum_state dak_ventusample_adapter)
target_include_directories(duckos-desktop-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../mobile-dak/native/include")
if(WIN32)
    target_link_libraries(duckos-desktop-core PUBLIC
        setupapi cfgmgr32 advapi32 pdh dxgi dinput8 dxguid ole32 uuid propsys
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
    target_include_directories(duckos-desktop-core PUBLIC "${ONNXRUNTIME_INCLUDE_DIR}")
    target_link_libraries(duckos-desktop-core PUBLIC "${ONNXRUNTIME_LIBRARY}")
    target_compile_definitions(duckos-desktop-core PUBLIC DAK_HAS_ONNXRUNTIME=1)

    if(DAK_ENABLE_ONNXRUNTIME_DML)
        if(NOT WIN32)
            message(FATAL_ERROR "DAK_ENABLE_ONNXRUNTIME_DML is Windows-only.")
        endif()
        if(NOT EXISTS "${ONNXRUNTIME_INCLUDE_DIR}/onnxruntime/core/providers/dml/dml_provider_factory.h")
            message(FATAL_ERROR "The ONNX Runtime SDK does not contain the DirectML provider factory header.")
        endif()
        target_compile_definitions(duckos-desktop-core PUBLIC DAK_HAS_ONNXRUNTIME_DML=1)
    endif()

    if(DAK_ENABLE_ORT_PLUGIN_EP)
        file(READ "${ONNXRUNTIME_INCLUDE_DIR}/onnxruntime_cxx_api.h" _ort_cxx_api)
        file(READ "${ONNXRUNTIME_INCLUDE_DIR}/onnxruntime_cxx_inline.h" _ort_cxx_inline)
        if(NOT _ort_cxx_api MATCHES "RegisterExecutionProviderLibrary" AND
           NOT _ort_cxx_inline MATCHES "RegisterExecutionProviderLibrary")
            message(FATAL_ERROR "DAK_ENABLE_ORT_PLUGIN_EP requires ONNX Runtime 1.24 or newer.")
        endif()
        target_compile_definitions(duckos-desktop-core PUBLIC DAK_HAS_ORT_PLUGIN_EP=1)
    endif()
elseif(DAK_ENABLE_ONNXRUNTIME_DML OR DAK_ENABLE_ORT_PLUGIN_EP)
    message(FATAL_ERROR "DirectML and plugin EP options require DAK_ENABLE_ONNXRUNTIME=ON.")
endif()
target_include_directories(duckos-desktop-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(MSVC)
    target_compile_options(duckos-desktop-core PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/W4>
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
    )
else()
    target_compile_options(duckos-desktop-core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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
    src/desktop_window.cpp
    src/desktop_window.hpp
    src/innovation_hub.cpp
    src/innovation_hub.hpp
    src/chrono_vault.hpp
    src/native_apps.cpp
    src/native_apps.hpp
    src/native_hardware_panels.cpp
    src/native_hardware_panels.hpp
)
target_link_libraries(duckos-desktop PRIVATE duckos-desktop-core dak-file-workbench dak-mora-innovation-core dak-mora-chrono-vault dak-mora-swarm Qt6::Widgets Qt6::Concurrent Qt6::Network)
target_include_directories(duckos-desktop PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(duckos-desktop PRIVATE
    DUCKOS_DESKTOP_VERSION="${PROJECT_VERSION}"
    DUCKOS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

if(MSVC)
    target_compile_options(duckos-desktop PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(duckos-desktop PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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
    add_test(NAME native-desktop-catalog COMMAND duckos-desktop-catalog-tests)

    add_executable(dak-file-workbench-tests tests/test_file_workbench.cpp)
    target_link_libraries(dak-file-workbench-tests PRIVATE dak-file-workbench Qt6::Core)
    add_test(NAME native-file-workbench-safety COMMAND dak-file-workbench-tests)

    add_executable(duckos-native-hardware-tests tests/test_native_hardware.cpp)
    target_link_libraries(duckos-native-hardware-tests PRIVATE duckos-desktop-core)
    add_test(NAME native-hardware-adapters COMMAND duckos-native-hardware-tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/models/add_float32.onnx")

    add_executable(duckos-dabi64-hardware-tests tests/test_dabi64_hardware_ops.c)
    target_link_libraries(duckos-dabi64-hardware-tests PRIVATE reaper-dabi64-host-abi)
    add_test(NAME native-dabi64-hardware-contract COMMAND duckos-dabi64-hardware-tests)

    if(WIN32 AND DAK_ENABLE_ONNXRUNTIME)
        if(ONNXRUNTIME_DLL)
            add_custom_command(TARGET duckos-native-hardware-tests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${ONNXRUNTIME_DLL}" "$<TARGET_FILE_DIR:duckos-native-hardware-tests>"
            )
        endif()
        if(ONNXRUNTIME_PROVIDER_DIR AND IS_DIRECTORY "${ONNXRUNTIME_PROVIDER_DIR}")
            file(GLOB _dak_ort_test_provider_dlls CONFIGURE_DEPENDS "${ONNXRUNTIME_PROVIDER_DIR}/*.dll")
            foreach(_provider_dll IN LISTS _dak_ort_test_provider_dlls)
                add_custom_command(TARGET duckos-native-hardware-tests POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_provider_dll}" "$<TARGET_FILE_DIR:duckos-native-hardware-tests>"
                )
            endforeach()
        endif()
    endif()

    # These cross-component regression sources are optional while their
    # canonical test implementations are maintained outside this repository.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_desktop_ipc.c")
        add_executable(duckos-desktop-ipc-tests ../tests/test_desktop_ipc.c)
        target_link_libraries(duckos-desktop-ipc-tests PRIVATE reaper-dabi64-host-abi)
        add_test(NAME native-desktop-ipc-queue COMMAND duckos-desktop-ipc-tests)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_desktop_capability.c")
        add_executable(duckos-desktop-capability-tests ../tests/test_desktop_capability.c)
        target_link_libraries(duckos-desktop-capability-tests PRIVATE reaper-dabi64-host-abi)
        add_test(NAME native-desktop-capability-grants COMMAND duckos-desktop-capability-tests)
    endif()

    add_test(NAME native-desktop-smoke
        COMMAND duckos-desktop --smoke-test --root "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set_tests_properties(native-desktop-smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 15
    )
endif()

if(WIN32 AND DAK_ENABLE_ONNXRUNTIME)
    if(ONNXRUNTIME_DLL)
        add_custom_command(TARGET duckos-desktop POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ONNXRUNTIME_DLL}" "$<TARGET_FILE_DIR:duckos-desktop>"
        )
    endif()
    if(ONNXRUNTIME_PROVIDER_DIR AND IS_DIRECTORY "${ONNXRUNTIME_PROVIDER_DIR}")
        file(GLOB _dak_ort_provider_dlls CONFIGURE_DEPENDS "${ONNXRUNTIME_PROVIDER_DIR}/*.dll")
        foreach(_provider_dll IN LISTS _dak_ort_provider_dlls)
            add_custom_command(TARGET duckos-desktop POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_provider_dll}" "$<TARGET_FILE_DIR:duckos-desktop>"
            )
        endforeach()
    endif()
endif()

install(TARGETS duckos-desktop RUNTIME DESTINATION release/bin)
