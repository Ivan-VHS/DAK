# C-family interoperability profile v1

**Repository:** `Ivan-VHS/Kaskad`  
**Status:** bounded build-and-test fixtures; mathematics and research ownership remain unchanged.

## Supported surfaces

| Language | Pinned surface | Verification |
|---|---|---|
| C | C11 | CMake, boundary, assembly and Swift checks |
| C++ | C++20 | Strict-warning test target; `std::optional` wrapper over C ABI |
| C# | C# 12 / .NET 8 | P/Invoke against a dedicated native shared library |
| Objective-C | Clang + Foundation | macOS compile-and-run probe |
| Objective-C++ | Clang++ / C++20 + Foundation | macOS compile-and-run probe |
| Assembly | GNU AS, NASM and Cortex-M4 Thumb | Existing ABI and cross-assembly checks |
| Swift | Swift 6 | Existing SwiftPM/XCTest checks |

## ABI boundary

All interop probes share only the bounded C ABI in `embedded-c/include/ivhs_native.h`: fixed-width `int32_t`, caller-owned output pointer, explicit null rejection and signed-overflow rejection. The function stores no pointer and allocates no memory. C++ maps status to `std::optional<int32_t>`; exceptions are not allowed across the C boundary. C# explicitly marshals C `bool` as one byte with `UnmanagedType.I1` and uses Cdecl. Objective-C and Objective-C++ call the same C API inside `@autoreleasepool`.

## Build and test

```sh
cmake -S examples/native-languages -B build/native-languages -DCMAKE_BUILD_TYPE=Release -DIVHS_C_STANDARD=11
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure
cmake --build build/native-languages --target ivhs_native_shared
LD_LIBRARY_PATH="$PWD/build/native-languages" dotnet run --project examples/native-languages/csharp/NativeInterop.csproj --configuration Release
swift test --package-path examples/native-languages
```

The Objective-C and Objective-C++ probes run on macOS CI. Foreign code is conformance-only and must not become a new authoritative implementation of Kaskad's mathematical models.

## Not claimed

CUDA, HIP, OpenCL C, C23, GPU execution, Windows x64 assembly and arbitrary ABI combinations are not enabled. Each requires pinned tooling and separate reproducible evidence.
