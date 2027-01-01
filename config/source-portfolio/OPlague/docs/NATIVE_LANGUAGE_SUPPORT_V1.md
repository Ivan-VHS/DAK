# OPlague — Embedded C / Assembly / Swift bridge v1

## Purpose

OPlague retains OPL/OPLAG ownership and its Rust application remains the product host. The C11 bridge provides a bounded terminal-safe evidence-text check; it rejects NUL, escape sequences and disallowed control bytes, without normalizing identifiers or asserting driver compatibility. Assembly is limited to byte search. Swift is a read-only evidence-report adapter. No device or driver mutation, loading or payload execution is permitted.

## Build and verify

```sh
cmake -S native/embedded -B build/native-embedded
cmake --build build/native-embedded --parallel
ctest --test-dir build/native-embedded --output-on-failure
cmake -S native/embedded -B build/native-embedded-c -DREPO_ENABLE_X86_64_ASM=OFF
cmake --build build/native-embedded-c --parallel
ctest --test-dir build/native-embedded-c --output-on-failure
swift test --package-path native/embedded
```

The Swift package uses the portable C fallback. The CMake target conditionally builds the x86-64 Assembly implementation on supported Linux hosts. No driver or device payload is parsed as executable code, loaded, installed, or modified by this bridge.

## Support boundary

This package supplements the existing Rust workbench; it does not replace the Rust product host, merge OPL with OPLAG, or claim driver compatibility. Unknown hardware state remains unknown. The bridge is strictly a read-only validation boundary for report text.
