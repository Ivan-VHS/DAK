# C-family interoperability profile v1

**Repository:** `Ivan-VHS/OPlague`  
**Status:** build-and-test conformance layer. These fixtures do not change the repository's canonical product language.

## Supported surfaces

| Language | Pinned surface | Validation |
|---|---|---|
| C | C11 | Existing CMake, boundary and assembly/Swift checks |
| C++ | C++20 | Strict-warning CMake target and `std::optional` wrapper over the C ABI |
| C# | C# 12 / .NET 8 | P/Invoke over a dedicated CMake shared library |
| Objective-C | Clang + Foundation | macOS compile-and-run probe |
| Objective-C++ | Clang++ / C++20 + Foundation | macOS compile-and-run probe |
| Assembly | GNU AS, NASM, Cortex-M4 Thumb | Existing host and cross-assembly checks |
| Swift | Swift 6 | Existing SwiftPM/XCTest suite |

## ABI contract

The single cross-language boundary is the C ABI in `embedded-c/include/ivhs_native.h`: fixed-width `int32_t`, caller-owned output pointer, null rejection and signed-overflow rejection. The function neither retains the pointer nor allocates memory. C++ maps status to `std::optional<int32_t>`; exceptions never cross the C ABI. C# uses Cdecl and `UnmanagedType.I1` for the native one-byte `bool`. Objective-C and Objective-C++ call the same C function inside `@autoreleasepool`. The .NET probe loads `ivhs_native_interop`; the existing static library remains unchanged for native and Swift targets.

## Build

```sh
cmake -S examples/native-languages -B build/native-languages -DCMAKE_BUILD_TYPE=Release -DIVHS_C_STANDARD=11
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure
cmake --build build/native-languages --target ivhs_native_shared
LD_LIBRARY_PATH="$PWD/build/native-languages" dotnet run --project examples/native-languages/csharp/NativeInterop.csproj --configuration Release
swift test --package-path examples/native-languages
```

## Not claimed

CUDA, HIP, OpenCL C, C23, Windows x64 assembly, GPU execution and arbitrary compiler/ABI combinations are not enabled. Each needs a pinned toolchain and dedicated conformance evidence. Foreign fixtures remain bounded adapters, not permission to execute untrusted code or to change OPlague's product architecture.
