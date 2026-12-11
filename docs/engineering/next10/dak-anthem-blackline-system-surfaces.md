# DAK ANTHEM BLACKLINE — System Surfaces v1

**Repository:** Ivan-VHS/DAK  
**Branch:** feat/anthem-blackline-system-surfaces  
**Scope:** converge the installed DAK ANTHEM PWA entry point on the BLACKLINE reference and implement its ten system surfaces as bounded mobile-shell functions.  
**Status:** Implementation committed on feature branch; pull request/review pending.

## Known / Inferred / Unknown

- **Known:** `mobile-dak/manifest.webmanifest` now starts at `index.html`; `blackline.html` is a compatibility redirect to the canonical shell.
- **Known:** DAK ANTHEM is a dependency-free PWA; BLACKLINE is its design language. The Android companion is a separate Compose application with a native Continuum state store.
- **Known:** the PWA has no authenticated JavaScript bridge into the Android Compose host. The host bridge capability allowlist does not itself grant device privileges.
- **Inferred:** the uploaded ten-panel BLACKLINE reference is the canonical PWA shell design.
- **Unknown:** exact Android devices/API levels, physical test hardware, native host transport readiness, and availability of optional browser APIs on the user's handset.
- **Tooling note:** repository-wide GitHub Languages API data was unavailable through the current connector endpoints. The selected languages below describe this scoped implementation, not a claimed Linguist report.

## Ten-stage forecast

| # | Stage / outcome | Acceptance evidence | Status |
|---:|---|---|---|
| 1 | Canonical PWA entry point and screen map | Manifest starts at `index.html`; legacy BLACKLINE URL redirects to it; ten screens exist in one shell | **Done** |
| 2 | Versioned shell state and safe command core | Normalisation, bounded state, safe import contract and terminal allowlist; 8 Node tests pass | **Done** |
| 3 | Implement ten BLACKLINE surfaces | Desktop, Apps, Files, Terminal, System, Settings, Store, Workspaces, Notifications and Control are present and wired | **Done** |
| 4 | User-mediated Files workflow | File and folder picker only; bounded text preview; no background enumeration, upload, write or delete | **Done** |
| 5 | Read-only Terminal and capability reporting | Commands allowlisted; browser APIs only; unavailable kernel/process/radio information is not fabricated | **Done** |
| 6 | Local workspaces, events, settings and notes | Versioned local persistence; workspace cap; settings export/import validation; bounded notes and event history | **Done** |
| 7 | DAK ecosystem catalogue | Workbench maturity labels distinguish local shell surfaces from disconnected native projects | **Done** |
| 8 | Offline and accessibility foundations | Service worker caches canonical shell assets; responsive layouts, reduced motion, contrast and scale controls | **Implemented; device/browser QA pending** |
| 9 | Regression, safety and route checks | Eight targeted Node tests pass; app/UX/service-worker scripts compile; static selectors and cache entries verified; Chromium visual smoke-test not completed in this container | **Partial — physical and visual QA pending** |
| 10 | Reviewable PR targeting main | Open PR, diff review, CI evidence and maintainer approval | **Pending** |

## Selected languages and rationale

- **JavaScript:** bounded shell state, browser capability adapters, file picker and interactions.
- **HTML:** accessible semantic screen structure.
- **CSS:** BLACKLINE responsive design, focus states, reduced-motion and high-contrast behavior.
- **Node.js tests:** the repository already uses ESM and `node:test`.

The implementation scope is a PWA user-space shell. No native C, Kotlin, kernel, bootloader or device-driver interface was modified.

## Implemented surfaces

- Desktop: local session summary, current workspace, pinned tools and recent events.
- Apps: searchable and filtered built-in launcher plus ecosystem workbench cards.
- Files: user-mediated files/folder picker, metadata list and bounded text preview.
- Terminal: deterministic read-only commands (`help`, `status`, `apps`, `time`, `storage`, `battery`, `network`, `workspace`, `notifications`, `open <known-target>`, `clear`).
- System: online status, optional Battery Status API, Storage Estimate API, display information and coarse browser hints.
- Settings: local theme, scaling, reduced motion, contrast, power saver, validated JSON import/export and local reset.
- Store: local catalogue and app visibility controls; no package installer.
- Workspaces: up to eight persisted local profiles and pinned app lists.
- Notifications: bounded local event journal; no OS-wide notification daemon or push transport.
- Control: UI-only toggles and sliders; no hardware radio, brightness or audio actuation.
- Additional Field Notes: bounded local notes in the browser profile.

## Security and product invariants

1. Quick controls are explicitly shell-local; they do not change Wi-Fi, Bluetooth, airplane mode, physical brightness or system volume.
2. Files enter the PWA only through a user-selected browser picker. No background file enumeration, path traversal, extraction, write, delete or upload.
3. Terminal commands are allowlisted, deterministic and read-only. No `eval`, shell, subprocess, command chaining or script interpreter.
4. System cards display only browser-provided values. Missing CPU/GPU/process/kernel data remains unavailable.
5. Store entries do not install packages. External workbenches remain catalogue records unless a real authenticated launcher exists.
6. Notifications and workspaces are local to this PWA; they are not described as OS-wide services or cloud-synchronized.
7. Android native and kernel milestones remain separate. No claim is made that this is a ROM, firmware, bootable image or privileged OS session.

## Validation

- Targeted `node:test`: 8/8 tests passed for the versioned state and terminal contracts.
- Current branch scripts compiled through the JavaScript runtime check.
- Ten required screen IDs verified; static app selectors resolve; offline cache includes all canonical shell assets.
- Terminal parser rejected shell chaining; settings import accepted the versioned contract.
- Full Chromium visual smoke-test did not complete in the container, so no screenshot/render QA is claimed.
- Android Gradle build and physical-device validation were not run; this PR does not change Android native code.

## Execution log

- Feature branch created from `main`.
- Forecast and scoped-language task record committed.
- Canonical ten-screen BLACKLINE PWA shell, state core, shell UX bridge, styles, service worker, docs and targeted tests committed to the feature branch.
- Next: open PR to `main`; rely on repository CI/review for merge eligibility.
