## Pytyliki native-evidence packet

**Branch family:** `native/<cpu|memory|abi|probe>/<change>` / `bench/<target>/<workload>` / `workstation/<surface>` / `integration/<contract>`

**Change class:** discovery / ISA-topology / benchmark / native-core / ABI-layout / resource-memory / CLI-report / workstation-UI / Reaper integration  
**Target:** x86-64 / Elbrus / other explicitly named target  
**Execution mode:** observation-only / bounded benchmark / native mechanism

### 1. Engineering outcome
What machine fact, native capability or workstation task becomes observable or verifiable?

### 2. Evidence source and scope
- Detection source/API and target:
- CPU/ISA/OS/ABI profile:
- Inputs, privilege level and permission assumptions:
- Unit, sampling interval, validity and uncertainty:
- Unsupported and unknown cases:

### 3. Native contract
- [ ] C11 ABI layout, version/size, alignment and calling convention are explicit.
- [ ] Ownership, pointer lifetime, bounds and cleanup are explicit.
- [ ] Integer overflow, allocation and time/iteration budgets are bounded.
- [ ] Hardware effects are capability-gated; observation remains read-only by default.
- [ ] Reaper remains the owner of domain policy and orchestration.
- [ ] No host-specific measurement is generalized to another target.

### 4. Measurement record
| Metric | Unit | Target/profile | Method | Samples | Result | Limitations |
|---|---|---|---|---:|---|---|
| | | | | | | |

### 5. Validation
- [ ] CMake configure/build and affected CTest targets.
- [ ] ABI/layout fixtures and consumer compatibility tests.
- [ ] Invalid descriptors, unsupported ISA and missing-data cases.
- [ ] Repeatability and resource-budget tests.
- [ ] CLI/report schema and UI evidence where affected.

Exact commands and CI links:

### 6. Integration and recovery
Related contracts/PRs, pinned revisions, merge order, fallback behavior and recovery:

### 7. Evidence status
Separate measured, inferred, simulated, unavailable and not-assessed. A benchmark is not a hardware certification.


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
