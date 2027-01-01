# Pytyliki — Embedded C / Assembly / Swift bridge v1

## Purpose

Pytyliki owns the portable C11 mechanism. The bridge provides overflow-safe span checks and bounded byte search for processor/memory evidence adapters. x86-64 Assembly accelerates only the byte-search leaf; the C fallback remains authoritative on other targets. Swift is a typed host adapter, not a new hardware-control surface. Discovery stays read-only; MMIO, DMA, firmware and privileged access remain outside this package.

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

The C library uses C11, fixed-size contracts, no heap allocation and no operating-system calls. CMake compiles it with freestanding/no-builtin flags. On x86-64 Linux, the optional Assembly leaf is compiled and exercised by the C regression executable; other targets use the portable C implementation. SwiftPM builds the portable C fallback and Swift adapter, so package consumers do not inherit an architecture-specific Assembly dependency.

## Support boundary

This package establishes an executable interop boundary and tests it. It does not imply a full foreign-language compiler, general-purpose runtime, hardware backend, or automatic execution of imported code. Domain semantics remain owned by this repository's canonical language and existing implementation. Unknown or unregistered adapters remain inspect-only.
