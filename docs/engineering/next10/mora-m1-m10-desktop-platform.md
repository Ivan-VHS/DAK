# MORA M1–M10 implementation forecast

**Task:** Deliver the native DAK desktop platform across M1–M10.  
**Branch:** `feat/mora-m1-m10-desktop-platform`  
**Baseline:** `main`, inspected 2026-12-10.  
**Status:** Architecture/contracts and an initial M1 bounded input-event queue are committed to this branch; builds, tests and target verification remain open.

## Outcome and invariants

Deliver one bootable, recoverable DAK graphical session with MORA as its sole desktop shell. Keep kernel mechanisms, privileged services, user-space compositor, shell presentation, Reaper policy and host-only previews distinct. Preserve existing ABI, boot contracts, session schema compatibility and the existing warm editorial MORA direction. Do not claim a browser preview or host Qt app is a DAK-native session.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Reconcile current M1–M10 source, contracts, package and boot boundaries | Repository reconnaissance | Inventory and ownership matrix references real paths and separates implemented from verified | Stale or overlapping components; retain canonical owners and document migration | High | In progress |
| 2 | Freeze versioned desktop service contracts and lifecycle graph | Stage 1 | JSON schema validates; each IPC boundary has owner, version, limits, errors and capability requirements | Existing ABI drift; add adapters, do not silently change ABI | High | Ready |
| 3 | Prove M1 graphics + input service on framebuffer and virtual display | Stage 2 | C unit tests, malformed/bounds tests, QEMU visible frame and input round-trip evidence | No kernel input/display device path; mark backend blocked and use a test backend only for unit tests | Medium |
| 4 | Complete M2 window lifecycle and M5 workspace transactions | M1, M2 contracts | Focus, geometry, stacking, tiling, multi-display and rollback tests | Current Reaper policies are decision-only; native service integration required | Medium |
| 5 | Integrate M3 MORA shell with compositor and system event broker | M1, M2 | Shell starts as session process, receives events, draws surfaces and handles shutdown | Existing package session is Xorg/browser-oriented; keep it explicitly compatibility-only until native session replaces it | Medium |
| 6 | Integrate M4 app catalog and process broker | M3, process/capability APIs | Manifest validation, path containment, launch/exit/failure tests and permission denial tests | Process ABI or package layout gaps; adapter behind stable interface | Medium |
| 7 | Complete M6 system service adapters and M7 atomic persistence/recovery | M3–M5 | Mocked service failure tests; crash-safe snapshot restore and schema migration tests | Hardware services unavailable in QEMU; distinguish simulated from hardware evidence | Medium |
| 8 | Implement M8 accessibility and M9 performance instrumentation | M1–M7 | Keyboard-only workflow, scale/contrast checks, frame-time/input-latency/memory reports | GPU and assistive bridge support may be incomplete; report unsupported capabilities | Medium |
| 9 | Integrate M1–M9 into live image and installer; add BIOS/UEFI graphical QEMU smoke | All modules | Reproducible image, serial boot milestones, framebuffer capture, input automation and install/rollback checks | Stage 1 boot is not desktop boot; add separate graphical acceptance gate | Medium |
| 10 | Final integration review, compatibility migration, release evidence and next forecast | All prior stages | Diff review, CI green, artifact hashes, known limitations and supported machine matrix | Physical hardware unavailable; do not infer hardware support from QEMU | Medium | Predicted |

## Known / Inferred / Unknown

### Known from repository
- DAK has a bounded C framebuffer compositor and Desktop IPC foundation.
- A wlroots/Wayland compositor and Wayland/EGL shell client exist as native source.
- Window and workspace Reaper policies validate decisions; policy files do not themselves create windows or kernel authority.
- MORA has a consolidated shell specification and host/native/browser implementations.
- Application catalog and launcher code exist.
- Accessibility and session policy contracts, plus a desktop-session schema, exist.
- The current live-build session script is Xorg/browser based and must not be mistaken for a native DAK kernel session.
- The QEMU smoke script currently validates Stage 1 boot markers, not a complete MORA desktop.

### Inferred
- The most coherent path is to preserve existing C graphics/IPC mechanisms, use a native user-space compositor for the first integrated desktop, and gradually replace host-only compatibility pieces with DAK-owned services.
- MORA should remain presentation/orchestration only; privileged device/process actions go through capability-checked brokers.

### Unknown / requires evidence
- Whether all native compositor targets build in the current CI image with pinned wlroots/Wayland versions.
- Whether the booted target exposes a usable framebuffer and input devices to the planned compositor service.
- Whether process creation, display, input and persistent storage APIs are available end-to-end in the target kernel.
- Whether any physical GPU, audio, network and power path has been validated on real hardware.
- Whether an end-to-end graphical image can currently boot to MORA without Xorg or a browser wrapper.

## Execution log

- 2026-12-10: Inspected repository engineering rules, MORA specification, C framebuffer compositor, Desktop IPC, window/workspace/session/accessibility policies, native compositor and shell sources, application catalog/launcher, live-build session script, and Stage 1 QEMU test.
- 2026-12-10: Created this branch and added the M1–M10 architecture contract and machine-readable module manifest.
- Not run: builds, unit tests, QEMU graphics tests, physical hardware tests. This change is architecture/contracts only.

## Next action

Implement the first dependency-ready runtime stage: connect the existing M1 framebuffer/input boundaries to a testable native graphics service contract, add focused C tests, and preserve a separate host compositor path until the target boot path can own it.
