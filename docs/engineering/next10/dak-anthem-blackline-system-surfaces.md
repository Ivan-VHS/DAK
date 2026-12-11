# DAK ANTHEM BLACKLINE — System Surfaces v1

**Repository:** Ivan-VHS/DAK  
**Branch:** feat/anthem-blackline-system-surfaces  
**Scope:** converge the installed DAK ANTHEM PWA entry point on the BLACKLINE reference and implement its ten system surfaces as bounded mobile-shell functions.  
**Status:** In progress

## Known / Inferred / Unknown

- **Known:** `mobile-dak/manifest.webmanifest` starts at `blackline.html`; `mobile-dak/index.html` is the README browser entry point. Both currently describe separate partial previews.
- **Known:** DAK ANTHEM is a dependency-free PWA; BLACKLINE is its design language. The Android companion is a separate Compose application with a native Continuum state store, a limited processor/device snapshot and offline VentuSample/K3/Reaper workbenches.
- **Known:** the current mobile host bridge has an explicit allowlist but the Android Compose app does not expose that JavaScript bridge. Arbitrary shell access, general file enumeration, radio control and system process inventory are not available to the PWA.
- **Inferred:** the uploaded ten-panel BLACKLINE reference should become the single canonical PWA shell at both the installed start URL and the README URL.
- **Unknown:** exact Android devices/API levels, physical test hardware, native session transport readiness and availability of optional browser APIs on the user's handset.
- **Tooling note:** the repository's GitHub Languages API endpoint was attempted but was not accessible through the available GitHub/web fetch endpoints. The implementation language selection below is therefore based on the directly inspected PWA files and existing Node test harness, not on a claimed Linguist report.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconcile the canonical PWA entry points and screen map | The installed start URL and README URL currently open different partial shells | Both routes resolve to the same ten-screen application; manifest and service-worker assets agree | Cached older shell; bump cache version and keep an alias route | High | Ready |
| 2 | Add a pure, versioned shell-state and terminal-command core | Needed before UI state can be persisted or commands accepted safely | Node tests cover corrupt state, bounds, settings import and terminal allowlist | Browser storage may be unavailable; degrade to session defaults | High | Predicted |
| 3 | Implement the ten BLACKLINE surfaces and responsive navigation | Depends on stable routes and state schema | Each surface opens from navigation; keyboard/touch back and search work | Small screens / large fonts; use scroll-safe stacked layout | High | Predicted |
| 4 | Connect user-mediated Files workflows | File screen needs a safe browser boundary | Picker-only import, bounded text preview, no directory enumeration or writes | Browser picker support varies; retain standard file input fallback | High | Predicted |
| 5 | Add read-only Terminal and live browser capability reporting | The mockup shows diagnostics; PWA must not fake OS authority | Commands are allowlisted; system page reports only available API values and explicit unavailable states | Some APIs absent; show Unknown/Unavailable rather than zero | High | Predicted |
| 6 | Persist Workspaces, local notifications, app visibility and preferences | These are user-visible shell functions, not privileged OS features | Reload persistence, bounded storage, export/import validation and local event history | Corrupt or full storage; safe defaults and visible failure | High | Predicted |
| 7 | Align BLACKLINE catalogue and Store maturity labels with DAK integrations | Existing Mora catalogue contains projects at mixed maturity levels | Every app entry distinguishes shell panel, native companion and not-connected integration | Catalog data can drift; label all launches as informational unless wired | Medium | Predicted |
| 8 | Offline, accessibility and interaction hardening | PWA must remain usable offline and with assistive settings | Service worker caches canonical assets; reduced motion, high contrast, focus order and touch sizes | Cache quota / browser variation; network fallback and cache recovery | High | Predicted |
| 9 | Run regression, safety and route checks; update docs | Needed to prove integration and keep engineering maturity truthful | Existing Node suite plus new shell tests pass; README/roadmap describe implemented vs gated features | CI or Android SDK may not be available; report exact local evidence | High | Predicted |
| 10 | Review diff and publish a reviewable PR | User asked to upload the implementation to DAK ANTHEM | PR targets main, includes scope, evidence, limitations and rollback notes | CI may reveal issues after PR; leave open and fix on the feature branch | High | Predicted |

## Selected languages and rationale

- **JavaScript:** browser interaction, local state adapters, file picker and feature detection.
- **HTML:** accessible semantic screens and form controls.
- **CSS:** BLACKLINE responsive design, focus states and reduced-motion behavior.
- **JavaScript / Node.js tests:** the repository already uses `node:test` and an ESM test harness.

The current Linguist inventory could not be retrieved through available tooling; no claim is made that this is the repository-wide language inventory. No native C/Kotlin/kernel interface is changed in this PWA-focused slice.

## Security and product invariants

1. UI toggles for Wi-Fi, Bluetooth, airplane mode, brightness and volume are explicitly shell-local controls; they do not claim to operate hardware.
2. Files enter the PWA only through a user-selected browser file picker. No background file enumeration, path traversal, extraction, write or delete is attempted.
3. Terminal commands are deterministic, read-only and allowlisted. No `eval`, shell, subprocess, script interpreter or command chaining.
4. System cards display only values returned by browser APIs, with provider/availability labels. Missing CPU/GPU/process/kernel data stays unavailable.
5. Store entries do not install packages. External DAK applications remain catalog/integration records unless a real authenticated launcher exists.
6. Notifications and workspaces are local to this PWA. They are not described as OS-wide services or cloud-synchronized.
7. Keep Android native and kernel milestones separate; do not modify ABI, boot, kernel or capability policy as part of this shell convergence.

## Execution log

- Branch created from `main`.
- Repository, mobile PWA entry points, BLACKLINE reference, current UX module, Android companion and native Continuum boundary inspected.
- Next: implement stages 1–6 in the feature branch, then run the narrow and repository-level Node checks available in the working environment.
