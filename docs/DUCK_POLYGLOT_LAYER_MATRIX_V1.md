# Duck — Polyglot System Layer Matrix v1

**Date:** 2026-12-26  
**Machine contract:** `.architecture/duck-polyglot-layer-matrix.v1.json`  
**C11 evidence gate:** `foundation/duck_layer_matrix.c`

This contract fixes the requested language ownership across Duck's 19 layers. It does not claim that all subsystems or hardware devices are already supported.

## Language ownership

| Duck layer | Primary language | Additional language |
|---|---|---|
| Bootloader | Assembly | C |
| CPU modes and context switching | Assembly | Reaper |
| HAL | C11 | Reaper |
| Monolithic kernel | Reaper | C11 |
| Isolated microkernel components | Reaper | Rust |
| Scheduler | Reaper | C11 |
| Memory manager | Reaper | C11, Assembly |
| System calls | Reaper | Assembly |
| USB, PCIe and NVMe | C11, Rust | Reaper |
| GPU drivers | C, Rust | Assembly |
| Filesystems | Reaper | C11 |
| Network stack | Reaper, Rust | C11 |
| Processes and services | Reaper, Rust | C++ |
| Compositor and Window Manager | C++ | Rust |
| Mora Desktop | C++ | Reaper |
| System utilities | Pytyliki | Reaper |
| Build and testing | Pytyliki | Python |
| Game runtime | C++ | Rust |
| AI infrastructure | C++, Rust | Python |

## Architecture constraints

Duck remains one modular-monolithic operating-system product. “Microkernel components” means isolated IPC, capability and service components; it does not relabel the kernel as a true microkernel. Kernel privilege, user-space services, driver execution, host tools and applications remain separate trust boundaries.

Reaper owns language semantics and typed OS policy/contracts. A Reaper contract can validate a scheduling, memory, syscall or device decision, but a native backend must enforce it. Assembly is limited to small architecture-specific entry/exit primitives. C11 owns freestanding hardware-facing mechanisms. Rust is admitted only after the target ABI, allocator, panic strategy and toolchain are qualified. C++ owns desktop and game/runtime application layers; hosted runtime features must not leak into freestanding kernel code. Pytyliki and Python remain utility, build, test and host-orchestration layers.

## Maturity model

The C11 registry has five cumulative levels. A release decision is recomputed from the evidence bitmask; it never trusts a caller-provided maturity label alone.

| Level | Required evidence |
|---|---|
| `specified` | Layer ownership and contract are defined. |
| `implemented` | Source exists and a reproducible target build passes. |
| `tested` | Implementation/build evidence exists and focused tests pass. |
| `integrated` | Tests pass and the layer is connected to its owning Duck execution path. |
| `release-verified` | All prior evidence exists and the exact release target is qualified. |

Evidence flags are cumulative: source (1), build (2), tests (4), integration (8), target qualification (16). Out-of-order evidence never promotes maturity. `duck_layer_matrix_release_ready()` succeeds only when all 19 correctly ordered records are release-verified. The function checks evidence supplied by the build/release pipeline; it does not manufacture evidence. Before admitting release, the C gate recomputes every record from its evidence mask and compares all derived fields; caller-edited maturity, order or missing-bit fields cannot be used as a shortcut.

## Current baseline and limits

The repository contains an experimental x86_64 Limine BIOS/UEFI Stage 1 path; native C/Assembly and host prototypes; Reaper reference contracts for memory, CPU admission, scheduling, IPC, syscalls, graphics, storage, networking and AI; native Qt/C++ and browser Mora surfaces; and host build/test tooling. These assets have different maturity levels.

The active Stage 1 path does not yet bring up a full process runtime, PID 1, a live service supervisor, a mounted persistent filesystem, a preemptive SMP scheduler, a complete USB/NVMe stack, production network drivers, a kernel-launched Mora session or universal GPU support. Code outside the active Stage 1 graph is not silently treated as integrated kernel functionality. Per-layer `baseline_status` and `boundary` values in the JSON manifest are authoritative.

## Release rule

Never claim “supports all hardware”, “supports every GPU”, “complete USB/NVMe”, “all CPUs” or “full desktop” from source presence or host tests alone. Report support for a named CPU/firmware/device/driver/ABI/release target only after reproducible builds, focused tests, emulator or physical-device evidence and an end-to-end boot/session test. Unqualified devices remain explicitly unsupported.

## Validation

```sh
python tools/verify_duck_polyglot_layer_matrix.py --check
python tools/verify_duck_polyglot_layer_matrix.py --self-test
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_duck_layer_matrix_tests
ctest --test-dir build --output-on-failure -R dak-duck-polyglot-layer-matrix
```
