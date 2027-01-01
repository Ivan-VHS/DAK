# Plan: Reaper-Only Hyper-Kinetic DAK OS

## Goal

Migrate DAK OS to one authored language, Reaper, and produce the freestanding kernel, system services, compositor, Mora session and applications with the Reaper toolchain. Do not break the existing boot chain by deleting native providers before compiler-generated parity exists.

## Architecture

- Reaper owns source, type/effect/capability rules, compiler, VM, object writer, linker, package tools and tests.
- DAK owns the target ABI, boot policy, kernel, device and security contracts, user-space service graph, Mora and release policy.
- A target-specific Reaper backend emits machine instructions and ELF images; no handwritten assembly or foreign runtime is linked in the final system.
- Hardware effects occur only through typed, bounded, capability-checked intrinsics.

## Stack

- Language: Reaper only for product and test source.
- Target: x86_64 DABI64 freestanding, little-endian.
- Existing Reaper lexer/parser/Typed AST/IR/VM/native AOT/ELF writers as the starting point.
- CI YAML is declarative wiring; runtime tests are .rpr.
- Stage-0 Python bootstrap is temporary and has a removal gate.

## Spec

- Surface object identity includes slot and generation; every lookup checks owner, workspace, rights and lifecycle.
- Frame submissions validate surface generation, damage rectangle, storage range, queue depth, command count and deadline.
- DABI64 IPC validates schema version, message kind, operation, sender/target, workspace, capability, payload length and sequence.
- Focus is represented by expiring kernel-issued leases; SAS is accepted only from trusted kernel provenance and is replay-protected.
- Workspaces own quotas and resource namespaces; cross-workspace transfers require broker authority.
- App launches require trusted signer, valid signature, non-revoked digest, explicit approval, broker grant and workspace admission.
- SAM samples require kernel/native provenance, monotonic time and ordered source sequence.
- Mora is an independent signed process with bounded restart and quarantine.
- Release promotion requires Reaper-only source closure, stage-2 self-hosting, verified native artifacts, boot evidence and hardware evidence.

## Global Constraints

- Do not remove native code until a Reaper-generated replacement passes equivalent tests.
- Do not represent policy as enforcement.
- Do not claim benchmarks or hardware compatibility without captured output.
- Every public contract is versioned and has negative tests.
- New subsystem maturity starts at policy-contract.

## Review Focus

- integer overflow and division-by-zero checks;
- stale generation and cross-owner attacks;
- replay, time reversal and expired lease handling;
- bounded allocations, queue depth and command count;
- session lock bypass and workspace namespace leakage;
- untrusted signature/telemetry provenance;
- reproducible image output and source-language closure.

## Implementation tasks

1. Add regression tests for all admission paths and failure cases.
2. Add Reaper surface, frame, IPC, focus, lock/SAS, workspace, catalogue, SAM and Mora recovery contracts.
3. Bind DAK compositor and DABI64 entry modules to the new contracts.
4. Register the new modules with explicit policy-contract maturity.
5. Add a two-engine CI gate (reference and VM).
6. Add the DAK target profile and ten compiler capability gates to Reaper.
7. Implement and test the first DABI64 native codegen slice (constant i64 return); continue with generic LIR lowering, call/argument lowering, relocations, linker, freestanding runtime and stage-2 rebuild.
8. Replace legacy native implementations subsystem-by-subsystem; remove them only after generated parity and QEMU/hardware tests.

## Verification

- Execute the DAK Hyper-Kinetic .rpr test file with Reaper's reference engine and VM.
- Run the existing DAK core-55, Secure Boot, application catalogue and recovery suites.
- Run Reaper target conformance with both engines.
- Run native build and boot only after corresponding Reaper-generated artifacts are available.
