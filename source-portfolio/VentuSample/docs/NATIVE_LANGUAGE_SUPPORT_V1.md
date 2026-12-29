# VentuSample — Embedded C / Assembly / Swift bridge v1

## Purpose

VentuSample keeps VENTU/VAS domain semantics and the current C++20/C11 offline DSP implementation. This C11 bridge adds a bounded, deterministic Q15 scalar gain primitive for embedded/offline workloads; it allocates no memory and opens no device. The x86-64 Assembly leaf is tested against the portable C arithmetic path. Swift exposes a typed host adapter only; this does not claim a live DAW, VST/AU host or hardware audio driver.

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

The native API accepts signed PCM16 input and Q15 gain in the inclusive range 0 through 131072 (0.0–4.0), rounds deterministically, and saturates to the PCM16 interval. CMake enables the x86-64 Linux assembly implementation only on supported hosts; SwiftPM uses the portable C fallback.

## Support boundary

This package is a bounded offline-DSP interop primitive. Existing domain DSP stays in its current C++20/C11 owners until a separately reviewed replacement proves numerical, audio, performance and output parity. No live device, real-time host, VST/AU or driver capability is implied.
