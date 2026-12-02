## DAK change dossier

**Branch family:** `boot/<area>-<change>` / `kernel/<arch>-<mechanism>` / `policy/<service>-<contract>` / `desktop/<surface>-<change>` / `release/<target>-<artifact>`

**Change class:** boot-chain / kernel mechanism / system ABI / Reaper policy / service / desktop-app / image-release / cross-repository adoption  
**Risk:** documentation-only / unprivileged / boot-critical / privileged / ABI-or-disk-format  
**Primary tree layer:** 

### 1. User or system outcome
What observable system capability, safety property or user task changes?

### 2. Ownership and dependency path
- Affected paths and owning subsystem:
- Reaper policy surface:
- Pytyliki mechanism surface:
- Cross-repository contracts and exact merge order:
- Why this change is one independently reviewable slice:

### 3. System boundary
- [ ] Kernel, host desktop, user-space service and application responsibilities remain distinct.
- [ ] Privileged operations and capability grants are explicit.
- [ ] Boot protocol, Boot Info, memory map, DABI64, syscall, storage or manifest effects are versioned where affected.
- [ ] No policy declaration is presented as native enforcement.
- [ ] Existing duckos/ compatibility paths are migrated only with parity evidence.

### 4. Failure, safety and recovery
Failure states, bounds, cancellation, rollback, boot recovery and data-preservation behavior:

### 5. Evidence matrix
| Claim | Target/profile | Command or artifact | Result | Link |
|---|---|---|---|---|
| Build | | | | |
| Boot/emulation | | | | |
| ABI/contract | | | | |
| Negative/failure path | | | | |

- [ ] QEMU/target evidence is named precisely; build success is not boot success.
- [ ] Hardware-only behavior is marked untested unless actually observed.
- [ ] Tests cover malformed external input and resource bounds.
- [ ] Docs, manifests and release claims match the implementation.

### 6. Rollout and merge
- Required parent PRs:
- Migration/recovery sequence:
- Exact head-SHA checks and independent approvals required:
- [ ] No direct push, force-push or branch-protection bypass.
- [ ] Workflow permissions are least-privilege.

### 7. Honest status
Implemented / partial / prototype / planned / not tested, with limitations and exact commands.
