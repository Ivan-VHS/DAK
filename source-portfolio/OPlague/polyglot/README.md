# VHS Polyglot ABI v1

Language-neutral interoperability for C11, C++17/20 and C# (.NET 8+). Modules may use their natural implementation language; hosts depend on a versioned C ABI, explicit memory ownership and capability policy.

This is an additive integration kit. It does not rewrite existing code, replace canonical language ownership, or make every toolchain mandatory for normal product builds.

## Components
- `include/vhs_polyglot.h`: versioned C ABI and module descriptor.
- `src/vhs_polyglot.c`: ABI/version/size validation and stable status names.
- `cpp/vhs_polyglot.hpp`: thin C++ wrapper; C++ types stay behind the C ABI.
- `csharp/`: .NET 8 P/Invoke consumer of the same native library.
- `tests/`: C and C++ positive, negative and layout checks.
- Cross-platform GitHub Actions workflow: C/C++/C# on Windows, Linux and macOS.

## Rules
1. C ABI is the only in-process cross-language boundary. Use unmangled `extern "C"`; never expose C++ classes, templates, STL types or exceptions.
2. Use fixed-width public scalars. This is a process-local ABI, not a wire format.
3. Version structs with `abi_version` and `struct_size`; reject mismatches and undersized layouts before reading later fields.
4. The allocating module owns deallocation. Prefer caller-owned buffers or opaque handles.
5. Text is UTF-8 and borrowed for the call unless ownership/lifetime are explicit. Buffer APIs also carry lengths.
6. Catch C++/C# exceptions before returning across C ABI; translate failures to stable status codes.
7. C# uses blittable structs, `IntPtr`/`nint`, explicit buffer lifetime and `CallingConvention.Cdecl`; no implicit managed references/delegates/GC handles.
8. Document thread-safety, overlapping calls, cancellation and shutdown for each module. ABI v1 grants no thread-safety guarantee.
9. Unknown modules/capabilities are denied by default. Hosts must enforce trust, sandbox, resource and permission policy before loading code.
10. A compiler or successful build is not proof of a verified adapter; support claims require ABI, behavior and platform conformance evidence.

| Language | Integration |
|---|---|
| C11 | Reference ABI and native interface |
| C++17/20 | Native implementation behind C ABI facade |
| C# / .NET 8+ | P/Invoke consumer; NativeAOT exports only after target-specific ABI tests |

C# managed assemblies are not ordinary native DLLs. Use P/Invoke for managed-to-native calls, verified NativeAOT shared-library exports for native-to-C#, or a versioned out-of-process protocol.

## Build
```sh
cmake -S polyglot -B build/polyglot -DCMAKE_BUILD_TYPE=Release
cmake --build build/polyglot --config Release --parallel
ctest --test-dir build/polyglot -C Release --output-on-failure
VHS_POLYGLOT_NATIVE_DIR="$PWD/build/polyglot/managed-native" dotnet run --project polyglot/csharp/VhsPolyglot.Smoke.csproj -c Release
```

The smoke code validates only ABI negotiation. It is not a generic plugin loader, sandbox or proof that arbitrary foreign code is safe to execute. Real modules require explicit ID/version, ownership, effects, capabilities, resource limits, lifecycle contracts and boundary tests.
