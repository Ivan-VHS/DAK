# Reaper OS Heritage: Copy, Migration and Implementation

**Owner:** DAK  
**Language/toolchain:** Reaper  
**Status:** the first inventory-defined 95-file heritage tranche is copied into DAK; native ABI/system-runtime targets and selected tests are wired; full parity and boot/device qualification remain open.

## Non-destructive migration rule

This work is a **copy-and-migrate operation**, not cleanup. The original files remain in `Ivan-VHS/Reaper`. DAK receives its own copies, DAK-owned paths, adapted identifiers, native build targets, tests, and OS integration. The Reaper source is not deleted or modified by this migration.

A later source deprecation is a separate decision and is prohibited until DAK has verified behavioral parity, build reproducibility, downstream migration, rollback, and release evidence. There is no delete step in this PR.

## Ownership

- **DAK** owns all operating-system semantics: kernel and processor policy, system services, process/syscall contracts, DABI64 target ABI, boot inputs, desktop/mobile shells, MORA policy, OS-specific code generation and target integration, tests, documentation, image assembly, and release qualification.
- **Reaper** owns its general-purpose language, parser, compiler/IR, VM/reference runtime, standard library, CLI, IDE/LSP/DAP, and language-development tools. DAK consumes the pinned Reaper toolchain; it does not move the generic compiler into the OS ownership boundary.
- DAK-specific `.rpr` files remain DAK source even though Reaper parses and executes them.
- Pytyliki remains the low-level hardware/processor mechanism provider where explicitly integrated; DAK owns its OS policy and adapter boundary.

## Imported heritage layout

| DAK path | Scope |
|---|---|
| `kernel/reaper-heritage/` | processor/kernel modules and self-hosted DABI64/kernel policy |
| `policy/reaper-heritage/` | boot, desktop, mobile, UI, and adaptive MORA contracts |
| `native/reaper/include/dak/reaper/` | imported DAK-owned C ABI and system-runtime headers |
| `native/reaper/src/` | imported DABI64, process, desktop, system-runtime, and target backend implementations |
| `native/reaper/tests/` | imported ABI, runtime, backend, native-smoke, and target tests |
| `boot/reaper-heritage/` | freestanding x86-64 entry, boot C stub, linker script, and target descriptor |
| `contracts/reaper/` and `.architecture/` | system-service and compiler target machine-readable contracts |
| `tools/reaper/` | DAK-owned target assembly helper |
| `docs/reaper-heritage/` and `examples/reaper-heritage/` | imported technical rationale, usage samples, and implementation history |

All imported OS-facing names and new DAK paths are normalized to DAK. The generic compiler remains a versioned dependency rather than being rebranded or copied as OS implementation.

## Additional processor-control and reliability heritage

The DAK processor-control contract, native C validation library and conformance fixture have also been copied and wired as DAK-owned sources. The DAK processor reliability/RAS policy module, fixture and design record have been copied under the DAK kernel and example trees. These modules validate policy and evidence only; they do not directly program APIC/MSR/firmware or claim real hardware diagnostics.

The DAK-owned target profile and its JSON Schema now live together in contracts/targets; the service host-call contract is in contracts/system-services. Both are removed from the Reaper-owned target/service-contract paths and validated from DAK CI.

The expanded kernel/boot/driver source set now also includes generic ABI contract, boot ordering, interrupt-vector, kernel-handle, memory-protection, privilege-transition, syscall and driver-ABI `.rpr` modules, plus native ABI self-hosted tests and target-runtime fixture. These are DAK-owned policy inputs; their actual semantics still have to pass the pinned Reaper parser/reference runtime and DAK integration tests.

## What is implemented in this tranche

### Native system boundary

The DAK root CMake project now declares:
- `dak_reaper_system_abi`: DAK-owned build of the imported system operation registry, DABI64 runtime validation, desktop IPC frame validation, and process/syscall return-frame validation.
- `dak_system_runtime`: DAK-owned system-service catalogue, capability/effect admission, adapter/profile validation, bounded parsing and runtime helper implementation.
- `dak_reaper_dabi64_codegen`: conditionally built against the pinned Reaper compiler submodule. It includes the copied DABI64 program lowering and DAK x86-64 DABI64 code emitter. This dependency is conditional because the general IR implementation belongs to Reaper.

### Native tests wired to CTest

- DABI64 runtime ABI validation
- DABI64 desktop request/response framing
- DABI64 process return-frame and user-range validation
- DAK system-runtime contracts and authorization
- DABI64 program execution/IR lowering and DAK code-generation tests when the pinned Reaper checkout is present

The copied LIR backend and its qualification fixture are retained in DAK but are not claimed as build-qualified until Reaper exposes a stable, linkable LIR verification/build target. It remains an explicit integration item, not silently treated as implemented.

## Inventory and provenance

The machine-readable file `contracts/reaper-os-heritage-import.v1.json` enumerates every one of the 95 inventory-defined source artifacts, its upstream path, upstream Git blob SHA, DAK destination, and migration status. The manifest also lists the two direct build dependencies (`system.h`, `system.c`) and the copied upstream license text.

This provenance is deliberately per-file. It permits future re-syncs without replacing DAK-specific adaptations, and it distinguishes source origin from present implementation maturity.

## Completion gates

1. **Inventory closure:** every OS-owned artifact in Reaper is classified; generic language/compiler files remain in Reaper only when they are genuinely toolchain-owned.
2. **Copy closure:** all OS-owned files have a DAK-owned copy, normalized path/identifiers, license provenance, and upstream SHA.
3. **Semantic adaptation:** contracts are reconciled with existing DAK APIs rather than shadowing existing subsystems; duplicate concepts are consolidated without losing source knowledge.
4. **Native build:** every C/C++/assembly implementation compiles from DAK-owned paths with pinned compiler and target configuration.
5. **Contract tests:** positive, negative, malformed, boundary, quota, failure and recovery scenarios pass in DAK CI.
6. **Runtime parity:** supported `.rpr` modules pass parser/reference-engine/VM execution; native and reference behavior agree on shared cases.
7. **Boot qualification:** freestanding inputs are reconciled with the current DAK boot chain, linked into an image, and verified in QEMU for boot, memory, process, syscall, interrupt, and recovery behavior.
8. **Device qualification:** platform-specific hardware paths have evidence on qualified hardware or faithful emulators.
9. **Release and rollback:** migration is reproducible, downstream consumers are mapped, fallback is tested, and release artifacts retain the source/toolchain pins.
10. **Optional Reaper deprecation:** only a separate proposal may remove duplicated OS-specific sources from Reaper, after all preceding gates pass. The current migration does not remove anything from Reaper.

## Evidence policy

A copied source file is not proof of runtime implementation. A CMake target is not proof that CI passed. A contract test is not proof of hardware behavior. This document records wiring and remaining gates; current CI results are reported from GitHub Actions separately.
