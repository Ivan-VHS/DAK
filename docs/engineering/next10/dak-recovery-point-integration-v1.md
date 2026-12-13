# NEXT-10 — DAK recovery-point integration v1

**Task:** prepare the INFERNAL CORE capsule prototype for integration into Ivan-VHS/DAK.  
**Branch:** `feat/dak-recovery-point-contract-v1`  
**Base:** `main` at `50b14dcd79c7fb98a6792ee8af5bb5f7d787937c`.

## Known / Inferred / Unknown

**Known**
- DAK is Reaper-first for policy and uses Pytyliki for low-level/native mechanisms.
- The current kernel is Stage 1; the complete process/session, VFS and durable storage paths are not present.
- `foundation/event_journal` is bounded caller-owned RAM storage and performs no I/O.
- `policy/specs/storage/journal.rpr` already describes payload → prepare record → commit marker ordering.
- DAK's native kernel baseline is freestanding C11 with x86-64 as the primary target; Elbrus remains a compatibility track.

**Inferred**
- The useful OS meaning of the capsule is an immutable recovery point for explicitly selected application/session state, not arbitrary machine-memory hibernation.
- The first safe integration deliverable is a Reaper policy contract plus independent conformance tests and a documented native-provider boundary.

**Unknown**
- When DAK's writable filesystem, process/session supervisor, DABI64 enforcement and trusted digest provider will be ready.
- Whether future product policy will permit any additional snapshot scope beyond application and user-session state.

## Ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit DAK architecture, standards, storage journal, event journal, workflow and prototype semantics | Exact source inspection and ownership map | Repository has legacy path references; rely on current source and document inconsistencies | High | Verified |
| 2 | Freeze the integration boundary and scope | Reaper policy vs Pytyliki native ownership; exclude unsupported process-memory and device capture | Avoid implying that a policy result performs an OS effect | High | Verified |
| 3 | Add the versioned recovery-point policy module | Descriptor, request, lifecycle, migration, publication and restore decisions | Reject malformed/unbounded descriptors; avoid invented cryptographic guarantees | High | Verified in branch |
| 4 | Add positive, negative and ordering conformance cases | Reaper syntax check plus tree-walk and VM execution | Import path or pinned-toolchain incompatibility; adjust only from actual errors | Medium | Ready |
| 5 | Add a dedicated pinned-Reaper CI workflow | Workflow runs both engines on the new suite | Submodule checkout/runtime packaging may differ in CI | Medium | Ready |
| 6 | Document prototype mapping, durability ordering and native gates | Doc must distinguish policy, volatile journal and real persistence | Keep future work out of current implementation claims | High | Verified in branch |
| 7 | Run the dedicated CI and resolve any contract/toolchain failures | Green source check, tree-walk and VM assertions | If CI fails, fix the narrow cause and rerun | Medium | Ready |
| 8 | Bind the provider design to the canonical Reaper RWAL ABI and define the DAK capability-facing provider contract | Requires a versioned Reaper record layout, DABI64, session generation, quiescence and storage ownership | Reaper `.wal` catalogue is currently design-only; do not invent a competing DAK record format | Low | Predicted |
| 9 | Implement bounded Pytyliki storage provider using canonical RWAL and crash-safe append/replay | Requires Reaper WAL ABI, writable filesystem/block I/O and digest provider | Power-loss semantics cannot be proven with policy tests alone | Low | Predicted |
| 10 | Add QEMU fault-injection, reboot recovery and target qualification | Requires stage 9 and a supported writable storage target | Keep restore feature policy-only until end-to-end evidence passes | Low | Predicted |

## Current delivery state

- Repository audit and ownership boundary: completed from the inspected DAK source.
- Reaper policy module, isolated tests, CI workflow and integration specification: added on the feature branch.
- Local Reaper execution, GitHub Actions result, native storage, session capture and restore: not yet verified/implemented.
