# VHS Polyglot ABI v1

A shared, language-neutral module boundary for **C11, C++17/20 and C# (.NET 8+)**. Modules keep their natural implementation language; hosts interact through a versioned C ABI and explicit ownership/capability contracts.

This kit is additive: it does not rewrite existing code or replace repository-specific language ownership. Toolchains are required only for this optional contract target.

- C11 provides the stable ABI and reference implementation.
- C++ uses a thin wrapper behind `extern "C"`; no C++ class, STL type or exception crosses the ABI.
- C# consumes the same native library through P/Invoke with blittable structs and Cdecl. NativeAOT exports require separate platform-specific verification.
- ABI structures use fixed-width fields, version and size checks; UTF-8 strings are borrowed for a call.
- Allocators own their deallocators. No managed references, GC handles or language exceptions cross the boundary.
- Unknown modules/capabilities are denied. This smoke kit is not a plugin loader or sandbox.

Build: `cmake -S polyglot -B build/polyglot`, `cmake --build build/polyglot --config Release`, `ctest --test-dir build/polyglot -C Release --output-on-failure`. For C#: set `VHS_POLYGLOT_NATIVE_DIR` to `build/polyglot/managed-native`, then run `dotnet run --project polyglot/csharp/VhsPolyglot.Smoke.csproj -c Release`.

Real modules must document lifecycle, threading, cancellation, resource limits, errors, capability requirements and ownership. A successful compile is not proof of adapter conformance.
