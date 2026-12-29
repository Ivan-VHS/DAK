# Native & Polyglot Toolchain v1

**Repository:** `Ivan-VHS/Pytyliki`  
**Status:** root-integrated native Assembly toolchain; CI verification pending  
**C fixture standard:** C11  
**Swift package mode:** Swift 6  
**Primary workstream:** hardware-native-engineering

## Purpose

The top-level Pytyliki CMake build detects and links the supported target
Assembly implementation into the native core. The existing host ABI fixtures
for GNU AS and NASM are included in the root build and CTest run on Linux
x86-64. The separate Swift package remains an interoperability fixture; it is
not a Pytyliki runtime dependency.

## Supported source and build surfaces

| Language | Supported surface | Build and verification |
|---|---|---|
| Embedded C | C11 project fixture; freestanding-compatible C source; fixed-width ABI; explicit overflow and pointer validation | CMake, host compiler, Clang `arm-none-eabi` cross-compile |
| Assembly | GNU AS x86-64 System V; NASM x86-64 System V; MASM Win64 x64; GNU AArch64, ARM Thumb-2 and RISC-V64 CPU-relax units | Root CMake links target units into Pytyliki core; CTest checks the C ABI bridge; CI cross-assembles embedded and cross-ISA units |
| Swift | Swift 6 package, library wrapper, executable sample, XCTest, C module import | Swift Package Manager; C interoperability through the declared C ABI |

The shared fixture lives in `examples/native-languages/`. The authoritative
public declarations are in
`examples/native-languages/embedded-c/include/ivhs_native.h`. The Swift wrapper
imports the C module and uses the same compiled implementation; it does not
duplicate the native calculation.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON \
  -DPYTYLIKI_ENABLE_ASSEMBLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure

# The standalone fixture remains available for focused interoperability work.
cmake -S examples/native-languages -B build/native-languages \
  -DIVHS_C_STANDARD=11 -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure

swift test --package-path examples/native-languages
swift run --package-path examples/native-languages ivhs-native-demo
```

For the bare-metal fixture, use a Clang toolchain with the ARM embedded target:

```sh
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding \
  -std=c11 -Wall -Wextra -Werror \
  -I examples/native-languages/embedded-c/include \
  -c examples/native-languages/embedded-c/ivhs_native.c \
  -o ivhs-native-cortex-m4.o

clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb \
  -c examples/native-languages/assembly/arm/cortex_m4_barrier.S \
  -o ivhs-cortex-m4-barrier.o
```

The workflow `.github/workflows/native-polyglot-conformance.yml` runs the root
Pytyliki Assembly bridge test, the GNU AS/NASM host ABI fixture, AArch64,
RISC-V64 and Cortex-M4 compile checks, plus the Swift 6 package tests. NASM is
installed in the host job so the NASM implementation is compiled and linked
rather than silently skipped.

## Repository ownership and safety

Pytyliki remains the canonical native-mechanism language. Embedded C is a bounded C11 ABI/bootstrap conformance surface; GAS/NASM fixtures test host and target calling conventions without replacing Pytyliki product logic.

These fixtures do not silently change the repository's canonical source
language, product ownership or existing migration boundaries. A foreign module
must remain an explicit adapter or bounded artifact until its supported subset,
source mapping, diagnostics, dependency closure, target ABI, capabilities,
resource limits, isolation policy and conformance evidence have been reviewed.
A successful compiler exit code is not permission to execute untrusted code.

The C/Swift boundary uses the C ABI, not the Swift ABI. No Swift ABI stability
across toolchain versions is claimed. GNU AS and NASM x86-64 fixtures use the
System V AMD64 calling convention. The MASM source uses the Windows x64
calling convention and is built only by an MSVC x64 configuration. The core
CPUID helper is enabled only on the verified x86-64 host ABIs; other targets
receive an explicit unsupported result rather than a guessed register mapping.
A missing CPUID leaf has a distinct status, separate from invalid arguments.
CI can require a selected Assembly backend so it cannot silently pass by
building only the portable C fallback. The CPU-relax hint is selected for
x86-64, AArch64, ARM Thumb-2 or RISC-V64 when a matching assembler target is
configured. The conformance workflow includes a Windows x64 MSVC/MASM build as
well as Linux and cross-assembler checks. These source units are compile/link
tested, not proof of privileged instruction access or physical hardware support.

The embedded C fixture is freestanding-compatible and performs no allocation,
filesystem, network or privileged operation. The Cortex-M4 barrier fixture is
only assembled; no MMIO, DMA, IRQ, firmware or device write is performed by CI.
Real target access requires the repository's existing capability and recovery
contracts.

## Acceptance boundaries

- Positive, negative, null-pointer and signed-overflow tests pass for the C ABI.
- GNU AS and NASM implementations return the same result through the x86-64 C ABI.
- Cortex-M4 C and Thumb assembly compile for `arm-none-eabi`.
- The root Pytyliki build links the selected Assembly objects into the native
  core and verifies the C wrapper/feature report through CTest.
- AArch64 and RISC-V64 CPU-relax objects cross-assemble.
- Swift 6 builds, imports the C module, links the same C implementation and
  passes the positive and overflow XCTest cases.
- Unsupported architectures, calling conventions and Swift platforms remain
  explicit gaps until their own conformance fixtures are added.
