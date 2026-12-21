# NEXT-10 — Reaper kernel runtime and IPC for DAK

**Task:** add Reaper-owned kernel admission contracts and a native bounded IPC transport.
**Branch:** feat/reaper-kernel-runtime-ipc-v1
**Baseline:** main at task start.
**Status:** implemented in source; CI and boot evidence pending.

## Outcome

Create a small, explicit kernel runtime boundary in Reaper and a corresponding native C11 IPC primitive. Keep Reaper responsible for declarative policy and service contracts; keep byte transport and memory ordering in native kernel code. Do not claim that policy validation loads ELF images, enters Ring 3, performs user copies, or activates process endpoints.

## Known / Inferred / Unknown

### Known (repository evidence)
- DAK owns OS source, its freestanding boot path, system-service policy and kernel enforcement.
- Reaper owns the language/compiler; DAK-owned .rpr files are the operating-system policy source.
- The current bootable Stage 1 ELF is assembled by boot/build-iso.sh from an explicit freestanding source list and enters at kernel/boot/entry.c.
- The Stage 1 boot path performs boot handoff checks and then halts. It is not yet a full process kernel.
- kernel/src/syscall.c defines the existing small syscall numbering (write=1, read=2, open=3, close=4, yield=5); this increment does not claim that all those handlers are active in the Stage 1 image.
- Existing kernel capability and audit ledgers are bounded and heap-free.

### Inferred
- The safest next runtime increment is a strict ELF64/DABI64/Ring-3 descriptor validator plus syscall admission checks using a trusted user-address limit and explicit capabilities.
- A single-producer/single-consumer ring is an appropriate first native IPC primitive because it can be fixed-capacity, allocation-free and guarded by C11 release/acquire ordering.
- Cloud, serverless, CDN, Kubernetes, browser DOM and client/server rendering concepts belong in higher-level services or tooling, not Ring 0 kernel code.

### Unknown
- Whether every construct in the new Reaper fixtures is accepted by the pinned Reaper reference interpreter and VM until CI executes both.
- Whether the boot image links and boots with the new atomic ring on the runner's toolchain until the BIOS and UEFI QEMU job completes.
- The final process ABI and endpoint lifecycle for user-visible IPC remain to be specified before connecting channels to actual processes.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect DAK ownership, Reaper grammar, syscall IDs and actual boot graph | Required before source changes | DAK ownership rules, existing syscall source and the real Stage 1 build path inspected | Multiple historical kernel directories; use the boot image's active source graph | High | Verified |
| 2 | Add ELF64/DABI64 user-image admission contract | Stage 1; establishes safe executable descriptor constraints | Positive and negative cases for format, architecture, Ring 3, alignment, bounds and overlap | Descriptor policy is not an ELF byte parser or loader | High | Implemented; unverified |
| 3 | Add trusted-limit syscall admission contract | Stage 2; syscall pointers must be checked against kernel-owned process state | Capability, sequence, transfer-range, path-length and interrupt-context checks | Do not accept user-supplied address-space limits | High | Implemented; unverified |
| 4 | Add bounded Reaper IPC channel policy | Requires stable message and endpoint tuples | FIFO sequence, rights, capacity, overflow, wrong receiver and draining-close cases | Keep the policy tuple consistent with native ring capacity | High | Implemented; unverified |
| 5 | Implement fixed-capacity C11 SPSC ring | Provides the native mechanism beneath Reaper policy | Null/bounds/FIFO/full/empty/payload/wrap tests; no allocation | SPSC only; multi-producer use requires separate serialization | High | Implemented; unverified |
| 6 | Link and initialize the ring in the real Stage 1 boot image | Makes the native mechanism part of the active ELF build | boot/build-iso.sh compiles and links it; entry self-check emits a stable serial marker | Boot self-check is not a live process IPC service | High | Implemented; unverified |
| 7 | Compose runtime and IPC through the processor-kernel Reaper module | Provides one DAK-owned Reaper-facing service surface | Processor service profile and wrapper calls in focused tests | Reaper module remains policy, not an interpreter running in Ring 0 | High | Implemented; unverified |
| 8 | Register CMake, Reaper reference/VM and strict C11 CI coverage | Automated regression gate | Root and standalone kernel-core tests, strict C11 workflow, Reaper checks on both engines | Failures may expose runner/compiler differences; fix before promoting status | Medium | Wired; pending CI |
| 9 | Verify Stage 1 build and BIOS/UEFI QEMU smoke checks | Proves the new object is linked and boot initialization is exercised | CI artifact plus serial marker in both boot modes | No local boot run performed in this environment | Medium | Wired; pending CI |
| 10 | Connect the next execution layer: real ELF loader, user-copy-safe syscalls, endpoint ownership and scheduler integration | Depends on stages 2–9 and existing page-table/process contracts | Native implementation and tests proving real user-mode execution and IPC delivery | Do not imply Ring 3 or process execution before these gates pass | Medium | Planned |

## Implemented source in this branch

- kernel/reaper-heritage/kernel_runtime.rpr: bounded ELF64/x86_64/DABI64/Ring-3 descriptor admission, non-overlapping page ranges, syscall ID/capability/sequence checks, transfer limits and interrupt-context blocking policy.
- kernel/reaper-heritage/kernel_ipc.rpr: channel lifecycle, FIFO message sequence, sender/receiver permissions, power-of-two capacity and graceful drain/close rules.
- kernel/reaper-heritage/processor_kernel.rpr: one exported service profile and wrapper surface for runtime and IPC contracts.
- kernel/core/ipc_ring.c / .h: no-heap C11 SPSC transport, release/acquire publication, capacity 2–64 (power of two), fixed 256-byte payload and defensive slot validation.
- kernel/boot/entry.c and boot/build-iso.sh: initialize the queue and perform a boot-time FIFO self-check; compile and link the ring into the actual Stage 1 ELF.
- tests/reaper/kernel_runtime_services_tests.rpr and tests/test_kernel_ipc_ring.c: Reaper policy cases and native C boundary/FIFO tests.
- Root and standalone kernel-core CMake, Reaper contract workflow, strict C11 workflow, and BIOS/UEFI QEMU serial assertions are wired to exercise the new code.

## Explicit non-claims

- The Reaper policy is not executed inside Ring 0. The CI Reaper interpreter evaluates the contracts outside the kernel.
- The image validator checks a descriptor; it does not parse ELF bytes, allocate pages, map segments or start a process.
- The boot-time ring exercise is an internal self-check; it does not expose endpoints to processes or user applications.
- The kernel Stage 1 image still halts after its current boot handoff. A live scheduler, Ring 3 context switch and end-to-end syscall/IPC path remain future work.
- This increment does not implement the glossary's cloud/serverless, web-rendering, orchestration or application-service concepts inside the kernel.

**Verification policy:** source edits and CI wiring are not test passes. Update the status only after the relevant workflow reports success; pending or failed checks must remain explicit.
