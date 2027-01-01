# C-family interoperability profile v1

**Repository:** `Ivan-VHS/VentuSample`  
**Status:** build-and-test conformance layer; product ownership is unchanged.

## Supported surfaces

| Language | Pinned surface | Verification |
|---|---|---|
| C | C11 | CMake, boundary, assembly and Swift checks |
| C++ | C++20 | Strict-warning build; `std::optional` wrapper over the C ABI |
| C# | C# 12 / .NET 8 | P/Invoke via a dedicated CMake shared library |
| Objective-C | Clang + Foundation | macOS compile-and-run probe |
| Objective-C++ | Clang++ / C++20 + Foundation | macOS compile-and-run probe |
| Assembly | GNU AS, NASM and Cortex-M4 Thumb | Existing host and cross-assembly checks |
| Swift | Swift 6 | Existing SwiftPM/XCTest suite |

## Boundary contract

The single cross-language boundary is the fixed-width C ABI in `embedded-c/include/ivhs_native.h`. The checked-add function validates the output pointer and signed overflow, never retains the pointer and performs no allocation. C++ maps status to `std::optional<int32_t>`; exceptions do not cross the C ABI. C# uses Cdecl and `UnmanagedType.I1` to marshal the native one-byte `bool`. Objective-C/Objective-C++ call the same function inside `@autoreleasepool`. The .NET probe loads `ivhs_native_interop`; the static library used by native and Swift examples is unchanged.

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

CUDA, HIP, OpenCL C, C23, Windows x64 assembly, GPU execution and arbitrary compiler/ABI combinations are not enabled. They need pinned toolchains and dedicated evidence. These examples do not add a foreign runtime dependency to VentuSample's product build.
