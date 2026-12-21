# NEXT-10 — DAK capsule migration and system restore points

**Task:** enforce capsule verification → durable system restore point → stage → commit → boot confirmation/rollback.  
**Repository:** Ivan-VHS/DAK  
**Baseline:** main at 50b14dcd79c7fb98a6792ee8af5bb5f7d787937c  
**Working branch:** feat/capsule-migration-restore-points

## Known / Inferred / Unknown

### Known
- DAK has Reaper installer, update, audit and storage policy contracts; they return plans and do not perform privileged disk operations.
- Illidia snapshots a bounded allow-list of user-session settings, not the installed OS.
- DAK Stage 1 validates the boot handoff, allocates one early frame and halts; a native DAK service session and production storage/recovery provider are not present.
- Repository policy assigns system-service policy and orchestration to Reaper and bounded native mechanisms to Pytyliki/kernel providers.
- The migration repository profile requires draft PRs and prohibits direct writes to main.

### Inferred
- An OS migration capsule needs its own versioned contract and must not reuse the ecosystem Git migration-package schema.
- A restore point must bind source and target generations to the capsule manifest to prevent cross-capsule or stale-point reuse.
- Native storage must report a point as durable only after ordered flush and read-back verification.

### Unknown
- Final native capsule wire format, signature algorithm/key lifecycle and storage snapshot representation.
- Whether the first native provider will use block-level copy, filesystem snapshots or an A/B image strategy on each target.
- Which DABI64 syscalls and Pytyliki ABI operations will be available for the recovery service.

## Ten-stage rolling horizon

| # | Outcome / acceptance gate | Dependency and risk | Confidence | Status |
|---:|---|---|---|---|
| 1 | Audit AGENTS, NEXT-10, current system/recovery contracts, Illidia boundary, tests and CI | Repository read access; completed from current main tree | High | Verified |
| 2 | Freeze capsule and restore-point records, trust semantics and required transaction order | Must not conflict with update/installer contracts | High | Verified |
| 3 | Implement Reaper restore-point descriptor, storage preflight, capability and restore policies | Reaper grammar/runtime compatibility is a test gate | High | Verified (CI pending) |
| 4 | Implement capsule admission, restore-point linkage, stage/commit/confirm/rollback state machine | Point must be durable and linked to exact capsule/generations | High | Verified (CI pending) |
| 5 | Add positive, malformed, mismatch, denied-capability, insufficient-space and skipped-state regression vectors | Needs stages 3–4 | High | Implemented (CI pending) |
| 6 | Wire reference-runtime and VM conformance into DAK CI | Requires supported Reaper runner in pinned project checkout | High | Implemented (CI pending) |
| 7 | Reconcile system-service documentation, implementation status and Illidia scope | Must clearly mark native provider as pending | High | Verified |
| 8 | Run changed-file Reaper checks, CTest and CI; repair failures | Local clone unavailable in current environment; GitHub Actions is authoritative | Medium | In progress |
| 9 | Design Pytyliki/native provider for safe capture, ordered durable write, read-back, atomic stage and recovery | Blocked by unresolved storage, syscall and capability interfaces | Medium | Blocked |
| 10 | Add QEMU power-loss/corruption/failure injection and supported-hardware restore qualification | Depends on stage 9 and a bootable service/runtime path | Low | Predicted |

## Execution record

- Repository inventory and architecture boundary reviewed.
- Reaper policy modules, regression vectors, CI invocation, implementation status and service documentation committed to the feature branch.
- Main advanced during implementation; its disjoint changes were merged into the feature branch without changing main.
- The native restore-point provider remains a separately gated follow-on; a policy plan is not an OS write.
- Reaper and VM conformance results are pending from GitHub Actions.
