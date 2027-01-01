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

## Design & UX review (required when a user-facing surface changes)

**Design impact:** (choose `UI` or `None`)  
**Surface(s) / affected screen(s):**  
**Evidence (screenshots, recording, test output, or justified N/A):**  

<!-- DESIGN_REVIEW_CHECKLIST:START -->
- [ ] **DR-01 Contrast and semantic color:** text, controls, overlays and status cues remain legible.
- [ ] **DR-02 Visual hierarchy and noise:** composition is clear; palette, tags and translucency stay controlled.
- [ ] **DR-03 Typography and localization:** glyphs, wrapping, numeric alignment, long content and 200% zoom are checked.
- [ ] **DR-04 Interaction and accessibility:** real controls, visible focus, keyboard order/shortcuts and 44×44 pt touch targets are checked where applicable.
- [ ] **DR-05 Product states and recovery:** loading, empty, error, disabled and success states plus safe retry/undo are covered.
- [ ] **DR-06 Motion:** Reduce Motion is respected and animation never blocks input.
- [ ] **DR-07 Responsive and performance:** supported compact/wide layouts, 16:9 4K/1080p, DPI scaling and long-content behavior are checked.
- [ ] **DR-08 Evidence and trust:** screenshots/tests or justified N/A are supplied; privacy, fallback and content provenance are checked.
<!-- DESIGN_REVIEW_CHECKLIST:END -->

See [DESIGN_REVIEW.md](../DESIGN_REVIEW.md) for the complete criteria, matrix and review protocol. For non-UI changes, set Design impact to `None` and explain briefly if the changed paths look like UI sources.


**Required running-app screenshot:** For visible UI changes, attach an actual screenshot of the built/running application showing the changed screen and state. A Figma frame or SVG concept alone is not evidence.

**Independent reviewer:** for visible UI changes, require an APPROVED review from someone other than the PR author on the current PR head commit. Approvals on earlier commits do not count.

## Ivan-VHS / Infernal Systems review

- [ ] The shared IVAN_VHS_STYLE_MANIFESTO.md and repository SYSTEM_CONTEXT.prompt were followed.
- [ ] Existing subsystem owners and contracts were reused before proposing new modules or parallel implementations.
- [ ] Local architecture, safety, security, license, API/ABI and resource-bound contracts remain intact.
- [ ] Side effects, failure paths, determinism and maturity claims are explicit and supported by evidence.
- [ ] Tests and documentation are synchronized with the affected behavior.
- [ ] User-facing changes preserve hierarchy, contrast, accessibility and the repository's design tokens.
- [ ] No secrets, biometric details or unrelated personal data were added.
