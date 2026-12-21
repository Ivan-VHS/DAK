# C-family interoperability profile v1

**Repository:** `Ivan-VHS/DAK`  
**Status:** bounded build-and-test fixtures; Duck's kernel and product ownership are unchanged.

## Supported surfaces

| Language | Pinned surface | Verification |
|---|---|---|
| C | C11 (freestanding fixture remains C11) | CMake, boundary and target compile checks |
| C++ | C++20 | Strict-warning CMake target, `std::optional` wrapper over C ABI |
| C# | C# 12 / .NET 8 | P/Invoke against dedicated shared C library; user-space tooling only |
| Objective-C | Clang + Foundation | macOS compile-and-run probe |
| Objective-C++ | Clang++ / C++20 + Foundation | macOS compile-and-run probe |
| Assembly | GNU AS, NASM and Cortex-M4 Thumb | Existing host ABI and cross-assembly checks |
| Swift | Swift 6 | Existing SwiftPM/XCTest checks; no kernel role |

## ABI boundary

The examples share only the C ABI in `embedded-c/include/ivhs_native.h`: fixed-width `int32_t`, a caller-owned output pointer, explicit null and overflow rejection. The function retains no pointer and performs no allocation. C++ maps status to `std::optional<int32_t>`; C++ exceptions never cross the C boundary. C# marshals native `bool` with `UnmanagedType.I1` and Cdecl. Objective-C/Objective-C++ call the same C contract. The .NET probe uses the shared `ivhs_native_interop` target; kernel and driver targets do not link managed or Objective-C runtimes.

## Verification

```sh
cmake -S examples/native-languages -B build/native-languages -DCMAKE_BUILD_TYPE=Release -DIVHS_C_STANDARD=11
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure
cmake --build build/native-languages --target ivhs_native_shared
LD_LIBRARY_PATH="$PWD/build/native-languages" dotnet run --project examples/native-languages/csharp/NativeInterop.csproj --configuration Release
swift test --package-path examples/native-languages
```

Objective-C and Objective-C++ compile-and-run on macOS CI. The DAK kernel, boot, interrupt, memory-management and driver paths remain C/assembly-owned; foreign-language fixtures are host-side only.

## Not claimed

CUDA, HIP, OpenCL C, C23, GPU execution, Windows x64 assembly, hardware access and arbitrary compiler/ABI combinations are not enabled without dedicated toolchains and evidence.
