# Reaper-to-DAK OS source ownership audit v1

**Owner:** Ivan-VHS/DAK  
**Audit date:** 2026-12-05  
**Status:** initial path inventory; migration is staged and not complete.  
**Related PRs:** DAK #395 (desktop/mobile policy), Reaper #639 (removal of the newly merged OS policy tranche).

## Decision

DAK owns all operating-system requirements, source, policy, target profiles, system-service contracts, kernel/boot artifacts, OS-specific examples, tests, documentation, integration and release evidence. Reaper is the programming language and its compiler/runtime/toolchain repository.

A `.rpr` file does not belong in Reaper merely because it is written in Reaper. If it defines DAK behavior, it belongs in DAK. Reaper may retain the reusable language/compiler implementation needed to parse, type-check, compile or execute DAK source, but DAK remains the canonical owner of the target OS contract and source.

## Initial Reaper-side inventory

The following Reaper-main paths were observed during the audit. This list is a migration inventory, not a claim that all paths are already copied or that each should be mechanically relocated without reviewing dependencies.

### A. DAK-owned OS contracts and policy — relocate or consolidate in DAK

| Reaper path | DAK destination / disposition | Notes |
|---|---|---|
| `language/duckos_system_services.v1.json` | `catalogs/` or another DAK-owned versioned system-service registry | DAK owns operation identity, capability requirements and provider ownership |
| `.architecture/duckos-system-services.v1.json` | DAK architecture/service registry | Correct the `project` owner to DAK and preserve schema/provenance |
| `language/targets/duckos-kernel.v1.json` | DAK target contract, with a compiler-consumable exported copy or adapter | DAK owns the approved OS target decision; Reaper owns generic target-profile loading semantics |
| `targets/duckos/boot_contract_v1.rpr` | `policy/specs/kernel/` | Reconcile with DAK Boot Info v1 and existing kernel boot contracts; do not create a second ABI |
| `docs/DUCKOS_TARGET.md` | DAK boot/target documentation | Merge the Reaper conformance limits with DAK's boot-info and kernel evidence |
| `docs/DUCKOS_DESKTOP_BOOT_CONTRACTS_V1.md` | DAK desktop/boot architecture | Consolidate with existing DAK Desktop and DuckBoot architecture documents |
| `docs/DUCKOS_SYSTEM_SERVICES.md`, `docs/DUCKOS_SYSTEM_SERVICE_CONTRACTS.md` | DAK system-service documentation and registry | DAK owns the service behavior, capability requirements and provider acceptance |
| `docs/DUCKOS_DABI64_HOST.md`, `docs/DABI64_DESKTOP_HOST_V1.md` | DAK ABI and native-host documentation | Preserve ABI layout, provenance and test compatibility |
| `docs/PROCESSOR_KERNEL_V1.md`, `docs/PROCESSOR_KERNEL_MODEL_V1.md` | DAK kernel/processor policy documentation | Compare against DAK `policy/specs/kernel/` and Pytyliki boundaries |
| `selfhost/kernel_*.rpr`, `selfhost/processor_kernel.rpr`, `examples/processor_kernel.rpr` | DAK kernel/scheduler policy and tests | Compare semantic overlap with existing DAK `dak/kernel/` and `policy/specs/kernel/`; consolidate, do not duplicate |
| `freestanding/reaper-os.json`, `freestanding/x86_64/*` | DAK freestanding/boot integration fixtures or remove after parity | Reconcile against DAK's real Limine entry, linker, startup and QEMU path before copying |
| `scripts/duckos_assemble.py` | DAK boot/image tooling | Move OS image assembly and ELF/ABI finalization under DAK release/build ownership |
| `examples/duckos_ritual_trap_grid.rpr` | DAK example or archive after scope review | Retain only if it expresses a current OS or DAK workflow requirement |
| `tests/test_duckos_target.py`, `tests/test_duckos_codegen.c` | Split: DAK owns OS contract fixtures; Reaper owns compiler-backend unit tests | Keep compiler conformance separate from OS behavior evidence |

### B. Reaper language/toolchain implementation — retain in Reaper, with DAK-owned requirements

These are compiler implementation surfaces, not the operating system itself:

- Reaper lexer, parser, semantic core, typed IR, verifier, optimizer, VM and reference runtime.
- Generic target/backend interfaces and reusable native code-generation machinery.
- The implementation of compiler passes, target-lowering extension points and compiler diagnostics.
- Reaper's general-purpose C17 toolchain and tests proving compiler mechanisms.

Target-specific details must be driven by a DAK-owned, versioned contract. Do not make Reaper's compiler repository the authoritative location for DAK syscall numbering, OS service definitions, boot protocol, kernel capabilities, device policy or image assembly.

The current observed target-specific compiler artifacts include:

- `src/codegen_duckos_lir.c`, `src/codegen_duckos_dabi64.c`;
- `include/reaper/codegen_duckos_lir.h`, `include/reaper/duckos_abi.h`;
- compiler-only tests such as `tests/test_codegen_duckos_lir.c`.

Their final split must preserve the Reaper compiler's generic implementation while moving DAK-owned ABI definitions, canonical target metadata, OS tests and provider integration to DAK. A compiler backend implementation may remain Reaper-owned only as language/toolchain code consuming the DAK target contract.

### C. Reaper-only product surfaces — do not misclassify as mobile OS

`docs/MOBILE_BACKEND_FOUNDATION_V1.md` describes a mobile companion/language-service backend for Reaper, not a mobile operating system. Reaper's CLI, Studio, LSP/DAP and general remote build APIs likewise remain language-tooling responsibilities. They must not be represented as DAK mobile OS services.

## Migration rules and gates

1. DAK is the canonical source of truth for every OS contract and behavior.
2. Copy or consolidate a source into DAK before removing its Reaper-side historical copy.
3. Preserve versioned schema IDs, ABI layouts, file formats, exact test vectors, authorship and licensing.
4. Reuse existing DAK contracts when semantics overlap; no second scheduler, window manager, service registry, boot-info ABI or MORA theme registry.
5. Keep the Reaper compiler/toolchain code needed to compile supported language constructs, but move DAK-specific requirements and acceptance fixtures to DAK.
6. DAK CI must consume the pinned Reaper toolchain as a dependency and prove the DAK-owned `.rpr` source with the supported reference/VM engines. Native OS claims require DAK's native build, emulator and device evidence.
7. Retire a Reaper-side OS artifact only after the DAK copy is complete, its callers/tests/docs are updated, and a DAK CI gate covers the replacement.
8. The cleanup PR for the first cross-platform policy tranche removes only the newly merged desktop/mobile/MORA files; it does not silently delete the older inventory above.

## Current migration status

- **Desktop/mobile/MORA tranche:** copied to DAK under `policy/specs/ui/`; integration fixture and tests under DAK `policy/tests/` and `tests/`; DAK PR #395 is open as a draft.
- **Reaper duplicate of that tranche:** removal is proposed in Reaper PR #639; the earlier Reaper PR #636 had already been merged, so the cleanup is a separate reviewable change.
- **Historical OS artifacts listed in this audit:** still require path-by-path consolidation and parity evidence. Their presence in an old Reaper checkout is not authorization to add more OS implementation there.
- **Reaper language/compiler/toolchain:** remains a pinned dependency and continues to own general-purpose language and compiler implementation.

Do not mark the DAK migration complete until every DAK-owned historical artifact has either been moved/consolidated with evidence or explicitly classified as a reusable Reaper language/toolchain implementation.
