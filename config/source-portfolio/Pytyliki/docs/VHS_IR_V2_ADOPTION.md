# VHS-IR v2 adoption — Pytyliki

**Role:** independent native verifier, bounded host ABI, target primitives and execution boundary.  
**Current status:** v1 verifier foundation exists; v2 verifier is not yet implemented or claimed.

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

- `src/vhs_ir_verify.c` and `src/vhs_ir_verify.h` — current C11 VHS-IR v1 verifier surface.
- `src/vhs_language_host.c` / `src/vhs_language_host.h` — host integration boundary.
- `conformance/` and native CTest fixtures — independent negative and boundary evidence.
- The current native verifier uses bounded caller-owned tables; preserve that no-allocation validation property where practical.

## Pytyliki responsibilities for v2

- Implement an independent C11 verifier for the v2 schema and closed opcode registry.
- Verify cross-block SSA dominance and block-argument typing, not just same-block forward references.
- Validate effect subsets separately from host-granted capabilities.
- Verify memory-token chains, ownership transitions, region lifetimes and cleanup on normal/exceptional/cancellation exits.
- Validate target profile, ABI, integer widths, alignment and resource budgets.
- Reject unknown opcodes, unregistered extensions, malformed source maps, unsupported concurrency models and out-of-profile operations.
- Publish a C ABI entry point and stable diagnostic codes for Reaper/Foundry integration.

## Native boundary

Pytyliki owns generic native mechanisms and the independent verifier. It does not become an implicit authority grant for arbitrary MMIO, DMA, device writes, process injection or unsafe FFI. Hardware and privileged operations require an explicit capability, a target-specific contract and independent tests.

## Acceptance gates

A v2 C11 verifier release requires a shared positive/negative corpus, fuzzing of malformed modules, deterministic output, bounded stack/memory behavior, cross-verifier parity with Reaper, and tests for dominance, block arguments, effects, memory tokens, ownership, cleanup and budgets. Until those pass, the v1 verifier remains a separate compatibility implementation.
