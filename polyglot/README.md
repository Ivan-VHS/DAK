# Duck Polyglot Platform ABI v2

This directory extends the existing VHS Polyglot ABI v1 without changing its exported symbols. ABI v2 adds length-prefixed module descriptors, explicit required/optional capability negotiation, bounded user-space buffers and a bounded event envelope. C11 is the canonical ABI implementation; C++, Rust, C#, Python, TypeScript and Lua consume it through language-appropriate wrappers or wire-level validators.

## Build and test

```sh
cmake -S polyglot -B build/polyglot -DBUILD_TESTING=ON
cmake --build build/polyglot --config Release
ctest --test-dir build/polyglot --output-on-failure
```

The Python CTest uses the just-built native library. The Rust crate lives at polyglot/rust/duck-platform-abi; run cargo test after installing Rust. The C# smoke project is at polyglot/csharp/VhsPolyglot.Smoke.csproj; set VHS_POLYGLOT_NATIVE_DIR to the CMake managed-native directory before dotnet run.

For the root Duck build, set DAK_BUILD_POLYGLOT_SDK=ON (the root project adds the SDK when a C++ compiler is available).

## ABI safety rules

- Every structure carries ABI version and structure size.
- Module IDs and versions are bounded ASCII spans with explicit lengths; the native code never scans beyond those lengths.
- Required capabilities must be a subset of the caller's granted mask. Optional capabilities are intersected with granted authority; they are never implicitly granted.
- Event payloads and byte buffers have hard limits and are borrowed for one call only.
- No language exception, C++ object, Rust trait object, GC reference, Lua table, QML object or Python object crosses the C ABI.
- This API validates metadata and authority claims; it is not a dynamic module loader, sandbox, driver installer or hardware probe.

## Language ownership map

duck-language-matrix.v1.json contains the exact 44 component rows supplied for Duck's kernel and desktop architecture. Every row starts at not_assessed. The validator intentionally refuses tested, integrated or release_verified rows without named verification targets. A language listed as primary or additional is an ownership decision, not evidence that its toolchain or implementation already exists.

The existing Duck GPU RHI, C11 framebuffer compositor, Reaper policy contracts, Pytyliki tooling and Mora implementation remain owned by their existing subsystems. This ABI is their interoperability boundary, not a replacement for those implementations.
