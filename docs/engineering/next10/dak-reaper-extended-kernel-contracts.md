# NEXT-10 — DAK extended-kernel Reaper contracts

**Task:** evaluate and integrate the supplied VFS / ELF / userspace / network / framebuffer proposal without claiming unsupported kernel behavior.
**Branch:** `codex/dak-reaper-extended-kernel-contracts`
**Baseline:** `main` at task start.
**Status:** execution in progress.

## Outcome

Add DAK-owned, executable Reaper policy contracts for the gaps exposed by the supplied proposal; reuse existing VFS, network and compositor contracts instead of forking them; document native enforcement boundaries and the implementation order. Preserve current kernel ABI, source ownership and maturity labels.

## Known / Inferred / Unknown

### Known (repository evidence)
- DAK owns OS source and Reaper `.rpr` policy; Reaper owns the language/compiler; Pytyliki owns qualified low-level mechanisms.
- The current freestanding path is an experimental x86_64 Stage 1 boot image, not a complete process kernel.
- `kernel/src/vfs.c` is a bounded RAM-backed filesystem with a fixed node/descriptor table; it has no block-device filesystem backend or mount tree.
- `kernel/src/process.c` implements a small cooperative kernel-mode process model; the architecture maturity register marks Ring 3 isolation and process execution as missing.
- `kernel/src/syscall.c` has a small dispatch surface and range checks; it is not proof of a full user-copy-safe DABI64 syscall boundary.
- Existing Reaper policy modules already cover VFS paths/mount admission, process lifecycle, VM mapping admission, IPv4/TCP/UDP/DNS and framebuffer/compositor descriptors.
- `kernel/graphics/framebuffer_compositor.c` is a bounded CPU compositor core; live kernel wiring, user-surface ownership, input routing and GPU command execution are separate gates.
- The supplied text uses syntax outside implemented Reaper grammar (`module`, `fn`, `struct`, `match`, `return`, raw `asm` and `for` ranges) and contains explicit placeholders.

### Inferred
- A safe next `.rpr` increment is pure metadata/descriptor validation for ELF64 images and process-exec admission, composed with existing VFS/VM/network/graphics policies.
- Actual ELF mapping, page-table mutation, Ring 3 transition, NIC/DMA, block I/O and framebuffer physical mapping must remain native DAK/Pytyliki mechanisms behind explicit contracts.

### Unknown
- Whether the existing standalone Reaper CI lane executes all `policy/specs/**` files or only the named suites.
- Whether the pinned Reaper checkout on the current DAK branch supports every helper used by the proposed new fixtures; this must be proven by the actual `--check`, reference and VM runs.
- The final user ABI / dynamic-linking policy for ELF userspace images; this increment will therefore admit only a bounded static ET_EXEC profile and reject ET_DYN.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Audit exact ownership, grammar, native source and current maturity | Required before writing | Source paths, current Reaper grammar and DAK maturity register inspected | Stale docs may conflict; prefer executable source and current contracts | High | Verified |
| 2 | Freeze v1 policy tuples and limits for ELF64 + user-exec admission | Stage 1; define an inspect-only boundary before code | Tuple schemas, arithmetic rules, W^X and unsupported-format policy documented | Avoid inventing an ABI; use passed target limits and reject ET_DYN | High | Ready |
| 3 | Implement a pure Reaper ELF64 admission module | Stage 2; new gap in existing policy set | Header, program-table, PT_LOAD, range, alignment, overlap and executable-entry validators | Grammar lacks typed records/bitwise ops; use bounded canonical list tuples and modulo arithmetic | Medium | Predicted |
| 4 | Implement process-exec / userspace boundary policy | Depends on stage 3 and existing VM/process policies | User-range, stack, syscall-buffer and capability admission cases | Must not imply Ring 3 or actual context switching | Medium | Predicted |
| 5 | Reuse and reconcile VFS contracts | Existing `policy/specs/storage/vfs.rpr` plus `kernel/vfs.rpr` | Cross-reference current path/mount rules; identify native RAM-VFS limit; no duplicate API | Existing native VFS may be legacy / not in Stage 1 image | High | Predicted |
| 6 | Reuse and reconcile network policies | Existing IPv4/TCP/UDP/DNS and stack policy | Explicit coverage table and known serial-number/transport gaps | TCP wrap-aware arithmetic and NIC/socket backend remain unimplemented | High | Predicted |
| 7 | Reuse framebuffer/compositor contracts | Existing graphics policy and CPU compositor | Descriptor constraints and ownership / overlap gates mapped | No GPU driver or kernel display service inferred from compositor unit tests | High | Predicted |
| 8 | Add one DAK-owned integration contract and focused positive/negative Reaper suite | Stages 3–7 | One test imports all policies; rejects malformed/oversized/overlapping/W+X inputs | Import resolution may be root-relative; follow established repo imports | Medium | Predicted |
| 9 | Run reference + VM policy checks and native DAK regression checks | Stage 8 | Exact commands and observed results; CI evidence where local runtime is unavailable | Runtime/submodule may not be available in the working environment; report blocked honestly | Medium | Predicted |
| 10 | Final diff review, maturity documentation, PR and refreshed horizon | Stages 1–9 | Clean scoped diff, no ABI changes, all statuses truthful, PR link | Do not merge or claim hardware behavior without evidence | High | Predicted |

## Execution notes

- This is an execution forecast, not completion evidence. Update statuses and this horizon after each milestone.
- No source is allowed to perform physical mapping, disk writes, network transmission, device I/O or privilege transitions merely because a policy decision returns allow.
- The supplied proposal is treated as an input design, not authoritative code. Its unimplemented comments and incompatible syntax are not promoted to shipped functionality.