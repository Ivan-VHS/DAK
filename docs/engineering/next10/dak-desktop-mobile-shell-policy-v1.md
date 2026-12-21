# NEXT-10 — DAK desktop/mobile shell policy v1

**Task:** establish the repository ownership boundary and add shared DAK desktop/mobile/MORA policy in DAK, using Reaper strictly as the source language and test toolchain.  
**Branch:** `feat/desktop-mobile-shell-policy-v1`  
**Baseline:** DAK `main`; OS ownership and existing UI/session/window contracts inspected before edits.

## Known / Inferred / Unknown

### Known
- DAK owns the operating system and has existing policy modules for desktop windows, session lifecycle, native-bridge events, theme and accessibility.
- Reaper is the language and toolchain used to author selected DAK policy source; the Reaper repository must not own DAK-specific OS source.
- DAK's `policy/specs/ui/` and `policy/tests/` are the current source locations for shared OS policy contracts.
- DAK has two Reaper submodule entries, `ecosystem/Reaper` and `federation/Reaper`, at the same pinned commit in the inspected tree.
- The current DAK desktop host application is not yet the kernel compositor or a kernel-launched user session.
- The mobile UI policy is reference/VM logic until native process, input, rendering and device providers are connected.

### Inferred
- The safest desktop increment should delegate to existing DAK `window_manager`, `shell_policy`, `session` and `native_bridge` modules instead of adding a competing window manager.
- Shared surface/input/portal contracts and a mobile app lifecycle can be added beside existing DAK UI policies without changing DAK kernel ABI.

### Unknown
- Which Reaper submodule path is canonical for every CI job and local developer environment; the test harness supports both registered DAK locations and an explicit `REAPER_SOURCE_DIR`.
- Native compositor, mobile device provider and privileged app-supervisor maturity must be established from fresh native tests, not policy fixtures.

## Rolling horizon

| # | Outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Correct repository ownership rule | DAK README, AGENTS and ownership doc state DAK owns OS source and Reaper owns language/toolchain only | Existing historical wording may be inconsistent; preserve historical docs but clarify current authority | High | Implemented |
| 2 | Add common DAK UI surface/input/portal contracts | Valid/invalid descriptor fixtures; bounded surface arithmetic; strict sequence; caller/scope/expiry/revocation checks | Existing native bridge has its own event envelope; keep the shared UI event descriptor distinct and use native bridge for desktop commands | High | Implemented |
| 3 | Integrate desktop profile with DAK session/window/native bridge | Reuse existing modules; tests reject locked sessions, foreign owners, offscreen/hidden windows, stale sequence and missing capabilities | Do not fork existing window-manager behavior | High | Implemented |
| 4 | Add mobile profile and app lifecycle policy | Valid/invalid profile, bounded quotas, legal transitions and foreground-only owner-bound touch routes | Quota metadata is not native resource enforcement | High | Implemented |
| 5 | Add shared MORA responsive policy | Desktop/phone/tablet layout, navigation, motion, density, accessibility and safe-area tests | A layout decision is not native rendering | High | Implemented |
| 6 | Add a reproducible cross-engine test harness | Syntax-check each module and run a deterministic fixture on tree-walk and VM | Reaper submodule may be absent locally; explicit path override and clear skip are supported | High | Implemented |
| 7 | Run branch CI and repair failures | Python test wrapper and Reaper engines pass in GitHub Actions against the pinned DAK submodule | Submodule layout or source compatibility may reveal issues | Medium | Ready / pending CI |
| 8 | Integrate desktop policy with native compositor and portal broker | Native surface lifecycle, DDP transport, damage and consent/permission tests | Depends on native providers and kernel process identity | Low | Planned |
| 9 | Integrate mobile shell with native app supervisor and input/device providers | Device-backed lifecycle, touch, power, sensor and permission tests | Requires target-qualified mobile platform support | Low | Planned |
| 10 | Validate end-to-end DAK desktop/mobile images | Reproducible image, install/update/recovery, emulator/device matrix and security review | No OS-completeness claim before measured target evidence | Low | Planned |

## Execution update

- Added DAK-owned Reaper policy modules under `policy/specs/ui/`.
- Desktop admission delegates to DAK's existing window manager, session and native-bridge contracts.
- Added a mobile app lifecycle/touch policy, shared surface/portal contract and responsive MORA layout policy.
- Added an integration fixture and Python test harness. CI configuration uses the recursive DAK submodule checkout and the pinned Reaper toolchain.
- Added the OS source ownership decision to DAK governance and documentation.
- Initial Reaper-side historical OS inventory was recorded in `docs/REAPER_OS_SOURCE_OWNERSHIP_AUDIT_V1.md`; general compiler/codegen mechanisms are distinguished from DAK-owned OS contracts.
- DAK PR #395 remains a draft and its focused policy CI and broader DAK workflows were queued when last inspected; no successful run is claimed.
- Reaper PR #636 had already merged the policy tranche before this ownership correction. Reaper PR #639 proposes removing those OS-specific files from the Reaper repository; it remains a draft and unmerged.
- No tests are yet claimed as passed in this work log; the branch CI run is the verification gate.
