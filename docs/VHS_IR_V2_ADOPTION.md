# VHS-IR v2 adoption — DAK / Duck OS

**Role:** OS runtime, kernel-facing services, process/memory/device boundaries and target-specific execution.  
**Current status:** existing Reaper DAK/DABI64 paths are partial and remain separately qualified.

## Canonical contract

All executable cross-language modules target **VHS-IR v2**. Reaper owns its semantic contract; the machine schema is [v2 IR schema](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v2/ir.schema.json), and the normative design is [VHS-IR v2 — Unified Executable IR](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_IR_V2_UNIFIED_EXECUTION.md). The shared opcode and repository/language registries are maintained in the Reaper repository under `language-fabric/v2/`.

A repository adapter must preserve the source language's observable behavior, source-byte spans, type identity, evaluation order, errors, ownership/lifetime, effects, ABI and resource limits. An adapter is not complete because a parser accepts a file or because a source-language name appears in a manifest.

## Required adapter lifecycle

1. Identify the exact language, version, dialect, compiler/toolchain and source digest.
2. Parse using the language's authoritative frontend and retain UTF-8 byte source maps.
3. Build a typed semantic model; preserve the source language's runtime profile.
4. Lower only supported constructs into registered VHS-IR v2 operations.
5. Run structural, CFG/dominance, type, effects, ownership, exception, concurrency and target-ABI verification.
6. Execute through a qualified VHS VM or backend and compare against the authoritative language runtime.
7. Publish conformance evidence and the exact implemented feature matrix.

Unverified constructs must fail closed or stay outside the executable module. They must not be silently replaced with a similar-looking operation.

## Existing implementation anchors

- `src/abi/` and the DABI64 contract — custom x86-64 calling convention and call-frame boundary.
- `kernel/`, `native/`, `runtime/`, `services/` — kernel and host execution responsibilities.
- `*.rpr` sources and Reaper-oriented kernel tests — source-level policy and integration fixtures.
- Existing assembly/ELF finalization is a backend slice; it is not a universal object writer or proof of complete runtime support.

## DAK responsibilities

- Publish a versioned target profile for each actually supported architecture and ABI.
- Consume only modules that have passed the common VHS-IR verifier.
- Lower supported operations to DABI64 or a separately qualified native ABI.
- Keep kernel syscalls, memory mapping, process creation, device operations and privileged services behind explicit effects and host capabilities.
- Validate layouts, alignment, relocation requirements, stack discipline, unwind behavior and startup/runtime contracts.
- Preserve source maps and diagnostics from the original language frontend.

## Security boundary

An IR declaration of `hardware.write`, `process.spawn`, `memory.unsafe` or `ffi.load` is not authorization. Duck OS grants each capability independently. A language adapter cannot bypass kernel policy by embedding a foreign call or by marking an operation target-specific.

## Acceptance gates

A DAK backend profile is executable only when verifier/backend opcode coverage, DABI64 calling tests, object/relocation/link tests, loader/startup tests, syscall capability checks, negative privilege tests and end-to-end execution fixtures pass. The existing custom ABI must not be mislabeled as System V.
