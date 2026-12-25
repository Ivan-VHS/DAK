cmake_minimum_required(VERSION 3.21)

option(DAK_ENABLE_VULKAN "Build the Vulkan hardware compute backend when the SDK is present" ON)
option(DAK_ENABLE_D3D12 "Build the Direct3D 12 hardware compute backend on Windows" ON)

include(GNUInstallDirs)

add_library(dak_hardware_backend STATIC hardware_backend.c)
target_include_directories(dak_hardware_backend PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../include
)
set_target_properties(dak_hardware_backend PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_hardware_backend PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_hardware_backend PRIVATE
        "$<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow;-Werror>"
        "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>"
    )
endif()

set(_dak_hardware_backend_count 0)

if(DAK_ENABLE_VULKAN)
    find_package(Vulkan QUIET)
    find_program(DAK_GLSLC_EXECUTABLE NAMES glslc)
    if(Vulkan_FOUND AND DAK_GLSLC_EXECUTABLE)
        enable_language(CXX)
        set(CMAKE_CXX_STANDARD 17)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        set(CMAKE_CXX_EXTENSIONS OFF)
        set_target_properties(dak_hardware_backend PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )

        set(_dak_spirv ${CMAKE_CURRENT_BINARY_DIR}/dak_matmul.comp.spv)
        add_custom_command(
            OUTPUT ${_dak_spirv}
            COMMAND ${DAK_GLSLC_EXECUTABLE}
                    -O
                    ${CMAKE_CURRENT_SOURCE_DIR}/dak_matmul.comp
                    -o ${_dak_spirv}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/dak_matmul.comp
            VERBATIM
            COMMENT "Compiling Duck Vulkan FP32 matrix-multiply shader"
        )
        add_custom_target(dak_vulkan_shaders DEPENDS ${_dak_spirv})
        add_dependencies(dak_hardware_backend dak_vulkan_shaders)
        target_sources(dak_hardware_backend PRIVATE vulkan_backend.cpp)
        target_link_libraries(dak_hardware_backend PRIVATE Vulkan::Vulkan)
        target_compile_definitions(dak_hardware_backend PRIVATE
            DAK_HAVE_VULKAN=1
            DAK_VULKAN_MATMUL_SHADER_PATH=\"${_dak_spirv}\"
            DAK_VULKAN_INSTALL_SHADER_PATH=\"${CMAKE_INSTALL_FULL_DATADIR}/duck/shaders/dak_matmul.comp.spv\"
        )
        install(FILES ${_dak_spirv} DESTINATION ${CMAKE_INSTALL_DATADIR}/duck/shaders)
        math(EXPR _dak_hardware_backend_count "${_dak_hardware_backend_count} + 1")
    else()
        message(STATUS "Vulkan backend disabled: Vulkan development package or glslc was not found")
    endif()
endif()

if(DAK_ENABLE_D3D12 AND WIN32)
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/dak_matmul.hlsl
        DESTINATION ${CMAKE_INSTALL_DATADIR}/duck/shaders)
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set_target_properties(dak_hardware_backend PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    target_sources(dak_hardware_backend PRIVATE d3d12_backend.cpp)
    target_link_libraries(dak_hardware_backend PRIVATE
        d3d12 dxgi dxguid d3dcompiler setupapi
    )
    target_compile_definitions(dak_hardware_backend PRIVATE
        DAK_HAVE_D3D12=1
        DAK_D3D12_MATMUL_SHADER_PATH=L\"${CMAKE_CURRENT_SOURCE_DIR}/dak_matmul.hlsl\"
        DAK_D3D12_INSTALL_SHADER_PATH=L\"${CMAKE_INSTALL_FULL_DATADIR}/duck/shaders/dak_matmul.hlsl\"
    )
    math(EXPR _dak_hardware_backend_count "${_dak_hardware_backend_count} + 1")
endif()

add_executable(dak-gpu-bench gpu_bench_cli.c)
target_link_libraries(dak-gpu-bench PRIVATE dak_hardware_backend)
if(MSVC)
    target_compile_options(dak-gpu-bench PRIVATE /W4 /sdl)
else()
    target_compile_options(dak-gpu-bench PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

install(TARGETS dak_hardware_backend dak-gpu-bench
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../../include/dak/graphics/hardware_backend.h
    DESTINATION include/dak/graphics)

if(BUILD_TESTING)
    add_executable(dak-hardware-backend-contract-tests
        tests/test_hardware_backend_contract.c)
    target_link_libraries(dak-hardware-backend-contract-tests PRIVATE
        dak_hardware_backend)
    if(MSVC)
        target_compile_options(dak-hardware-backend-contract-tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak-hardware-backend-contract-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-hardware-backend-contracts
        COMMAND dak-hardware-backend-contract-tests)

    add_test(NAME dak-hardware-backend-enumeration COMMAND dak-gpu-bench list all)
    set_tests_properties(dak-hardware-backend-enumeration PROPERTIES
        SKIP_RETURN_CODE 2
    )
endif()
