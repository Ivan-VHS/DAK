# Duck OS — Embedded C / Assembly / Swift bridge v1

## Purpose

DAK owns OS-specific boot/kernel contracts. The C11 bridge provides overflow-safe page-aligned memory-range checks and bounded boot-argument validation; the x86-64 Assembly leaf only scans bounded byte ranges. Swift is a host-side metadata adapter, never kernel code. No physical memory access, MMIO, DMA, firmware write, driver load or host mutation is performed by this package.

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

The C target is a freestanding-friendly C11 leaf with explicit range and string bounds. The assembly implementation is optional and only selected for x86-64 Linux; SwiftPM links the C fallback for host-side tooling. These checks validate metadata only: they do not map physical pages, access MMIO, configure DMA or install drivers.

## Support boundary

The bridge does not replace DAK's kernel, bootloader, DABI64, Reaper policy contracts or Pytyliki native ownership. Swift cannot be linked into the freestanding kernel target. OS-specific implementation remains in DAK and must preserve boot, syscall, driver ABI and on-disk contracts.
