cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(VhsPolyglotContract VERSION 2.0.0 LANGUAGES C CXX)
else()
  if(NOT CMAKE_CXX_COMPILER_LOADED)
    enable_language(CXX)
  endif()
endif()

include(CTest)
if(NOT DEFINED DAK_ENABLE_SANITIZERS)
  option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer for the SDK" OFF)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(_bin "${CMAKE_CURRENT_BINARY_DIR}/bin")
foreach(_kind RUNTIME LIBRARY ARCHIVE)
  set(CMAKE_${_kind}_OUTPUT_DIRECTORY "${_bin}")
  foreach(_cfg Debug Release RelWithDebInfo MinSizeRel)
    set(CMAKE_${_kind}_OUTPUT_DIRECTORY_${_cfg} "${_bin}")
  endforeach()
endforeach()

add_library(vhs_polyglot SHARED
  src/vhs_polyglot.c
  src/duck_platform_abi.c
  include/vhs_polyglot.h
  include/duck_platform_abi.h
)
target_include_directories(vhs_polyglot PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(vhs_polyglot PRIVATE VHS_POLYGLOT_BUILD=1)
set_target_properties(vhs_polyglot PROPERTIES
  C_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)

add_library(duck_platform_cpp INTERFACE)
target_include_directories(duck_platform_cpp INTERFACE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/cpp"
)
target_link_libraries(duck_platform_cpp INTERFACE vhs_polyglot)

if(MSVC)
  target_compile_options(vhs_polyglot PRIVATE /W4 /WX)
else()
  target_compile_options(vhs_polyglot PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
if(DAK_ENABLE_SANITIZERS)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(vhs_polyglot PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(vhs_polyglot PUBLIC -fsanitize=address,undefined)
  else()
    message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
  endif()
endif()

if(BUILD_TESTING)
  add_executable(vhs_polyglot_abi_c tests/abi_c_test.c)
  target_link_libraries(vhs_polyglot_abi_c PRIVATE vhs_polyglot)
  target_include_directories(vhs_polyglot_abi_c PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

  add_executable(vhs_polyglot_abi_cpp tests/abi_cpp_test.cpp)
  target_link_libraries(vhs_polyglot_abi_cpp PRIVATE duck_platform_cpp)

  add_executable(duck_platform_abi_c_test tests/platform_abi_test.c)
  target_link_libraries(duck_platform_abi_c_test PRIVATE vhs_polyglot)
  add_executable(duck_platform_abi_cpp_test tests/platform_abi_cpp_test.cpp)
  target_link_libraries(duck_platform_abi_cpp_test PRIVATE duck_platform_cpp)

  foreach(_target vhs_polyglot_abi_c vhs_polyglot_abi_cpp duck_platform_abi_c_test duck_platform_abi_cpp_test)
    if(MSVC)
      target_compile_options(${_target} PRIVATE /W4 /WX)
    else()
      target_compile_options(${_target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
  endforeach()
  if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    foreach(_target vhs_polyglot_abi_c vhs_polyglot_abi_cpp duck_platform_abi_c_test duck_platform_abi_cpp_test)
      target_compile_options(${_target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
      target_link_options(${_target} PRIVATE -fsanitize=address,undefined)
    endforeach()
  endif()

  add_test(NAME polyglot.abi.v1.c COMMAND vhs_polyglot_abi_c)
  add_test(NAME polyglot.abi.v1.cpp COMMAND vhs_polyglot_abi_cpp)
  add_test(NAME polyglot.abi.v2.c COMMAND duck_platform_abi_c_test)
  add_test(NAME polyglot.abi.v2.cpp COMMAND duck_platform_abi_cpp_test)

  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME polyglot.language-matrix
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_language_matrix.py")
    # Loading an ASan-instrumented shared library into an uninstrumented
    # Python interpreter requires platform-specific LD_PRELOAD handling.
    if(NOT DAK_ENABLE_SANITIZERS)
      add_test(NAME polyglot.abi.v2.python
        COMMAND "${CMAKE_COMMAND}" -E env
          "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/python"
          "DUCK_POLYGLOT_LIBRARY=$<TARGET_FILE:vhs_polyglot>"
          "${Python3_EXECUTABLE}" -m unittest -v test_duck_platform)
    endif()
    add_test(NAME polyglot.language-matrix.python
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_language_matrix.py")
  endif()

  find_program(TSC_EXECUTABLE tsc)
  if(TSC_EXECUTABLE)
    add_test(NAME polyglot.typescript.wire-contract
      COMMAND "${TSC_EXECUTABLE}" --noEmit --strict --target ES2020
      "${CMAKE_CURRENT_SOURCE_DIR}/typescript/duck-platform.ts")
  endif()

  find_program(LUA_EXECUTABLE NAMES lua lua5.4 lua5.3)
  if(LUA_EXECUTABLE)
    add_test(NAME polyglot.lua.wire-contract
      COMMAND "${LUA_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_duck_platform.lua"
      "${CMAKE_CURRENT_SOURCE_DIR}/lua")
  endif()

  find_program(DOTNET_EXECUTABLE dotnet)
  if(DOTNET_EXECUTABLE)
    add_test(NAME polyglot.abi.v1-v2.csharp
      COMMAND "${CMAKE_COMMAND}" -E env
        "VHS_POLYGLOT_NATIVE_DIR=${CMAKE_CURRENT_BINARY_DIR}/managed-native"
        "${DOTNET_EXECUTABLE}" run --project
        "${CMAKE_CURRENT_SOURCE_DIR}/csharp/VhsPolyglot.Smoke.csproj" --configuration Release)
  endif()

  find_program(CARGO_EXECUTABLE cargo)
  if(CARGO_EXECUTABLE)
    add_test(NAME polyglot.abi.v2.rust
      COMMAND "${CMAKE_COMMAND}" -E env
        "DUCK_POLYGLOT_NATIVE_DIR=${_bin}"
        "RUSTFLAGS=-L native=${_bin}"
        "LD_LIBRARY_PATH=${_bin}:$ENV{LD_LIBRARY_PATH}"
        "${CARGO_EXECUTABLE}" test --manifest-path
        "${CMAKE_CURRENT_SOURCE_DIR}/rust/duck-platform-abi/Cargo.toml")
  endif()

  add_custom_command(TARGET vhs_polyglot POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/managed-native"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
      "$<TARGET_FILE:vhs_polyglot>"
      "${CMAKE_CURRENT_BINARY_DIR}/managed-native/$<TARGET_FILE_NAME:vhs_polyglot>"
    VERBATIM)
endif()

install(TARGETS vhs_polyglot
  RUNTIME DESTINATION bin
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
)
install(FILES include/vhs_polyglot.h include/duck_platform_abi.h DESTINATION include/duck)
install(FILES cpp/duck_platform.hpp DESTINATION include/duck)
