# Native Application 2026 — Duck OS implementation contract

**Product profile:** Duck OS platform foundation and MORA shell experience.

> This is a versioned implementation contract, not a claim that every capability is already shipped. Status is conservative and tied to repository evidence.

## Product boundary

x86_64 boot/kernel foundations, native contracts, MORA host desktop and separate browser/mobile shells.

**Technology surfaces:**
- C/C++ kernel and platform contracts
- Native Qt host desktop and MORA shell
- Experimental native compositor and shell components
- Separate browser and mobile host surfaces

**Current evidence:**
- `README.md`
- `native/kernel/`
- `native/desktop/compositor/main.c`
- `native/desktop/shell/main.c`
- `desktop/shell-ux.js`
- `mora/native/main.cpp`

**Non-goals:**
- A host desktop or browser shell is not a booted Duck kernel session
- An experimental compositor is not proof of a complete GPU-accelerated desktop
- Unimplemented services must not be implied by shell mockups or policy files

## Architecture contract

Use one-way dependency flow: Domain → Platform adapters → Persistence/IPC → Presentation. OS services and host applications must not be confused with kernel guarantees.

| Layer | Requirement |
|---|---|
| Domain core | Pure rules, bounded input, typed results and explicit state machines. |
| Platform abstraction | Narrow per-platform adapters with explicit capability checks. |
| Persistence | Local source of truth, versioned schemas, atomic writes and recovery where durable state exists. |
| Worker/I/O | Event-driven work outside the UI thread; no blocking disk/network/device enumeration in presentation. |
| Presentation | Native controls and immutable state snapshots, with accessible semantics. |
| Privileged host | Separate least-privilege boundary; no UI code or broad shell code in the kernel. |

## Implementation maturity

| Capability | Status | Evidence-based note |
|---|---|---|
| native ui | **PARTIAL** | Native Qt host desktop and experimental native shell components exist; README keeps host and kernel sessions distinct. |
| local first | **PARTIAL** | MORA preferences and host-shell state are local; a system-wide transactional settings service is not yet established. |
| command palette | **PARTIAL** | The browser MORA shell includes a keyboard command palette; native global hotkey integration is not established. |
| shell integration | **PARTIAL** | MORA shell surfaces and native shell/compositor foundations exist; OS-level tray, file verbs and service contracts remain staged. |
| gpu materials | **PLANNED** | GPU compositing/material effects remain a target until a verified renderer and frame-pacing tests exist. |
| accessibility | **PARTIAL** | Reduced-motion and high-contrast preferences exist in the host shell; full accessibility-tree coverage remains unverified. |

A diagram, policy file or roadmap does not by itself establish a running platform service.

## Design, graphics and rendering

The semantic tokens are in `design-system/native-application-2026.tokens.json`; the vector mark is in `assets/native-2026/duck-mark.svg`. They extend the existing IVHS Triad 22 palette.

- Base canvas and content surfaces remain opaque; restrained Liquid Glass is limited to navigation and transient controls.
- Glass has an opaque fallback and is disabled for high contrast, reduced transparency and battery-saver modes.
- Bento layouts reflow before using horizontal overflow. Logs, terminal text and scientific data never use translucent surfaces.
- Spring transitions are interruptible; Reduced Motion removes spatial movement.
- SVG assets are self-contained, accessible and free of remote dependencies.

## Shell and local state

Every shell extension is an independent capability with an opt-in setting and a narrow IPC contract. Tray, global overlay, context menu, notifications and deep links must not be treated as available until their owning native service is implemented and tested.

Local settings and workspaces remain available offline. Synchronization, device discovery and update services require separate authenticated transports, explicit privacy consent, signed manifests and rollback behavior.

**Product boundary:** Keep the kernel, native host desktop, browser shell and mobile PWA as separately qualified execution surfaces.

## Performance, security and accessibility

| Metric | Target | Qualification |
|---|---:|---|
| Cold start to first usable frame | ≤ 250 ms | Target only; pin hardware and measure repeatedly. |
| Idle average CPU | ≤ 0.1% | Event-driven idle measured over 60 seconds. |
| Search p95 | ≤ 50 ms | Fixed corpus with cold/warm cache results. |
| Frame pacing | Follow display refresh up to 240 Hz | Only on a verified renderer/platform path. |
| Idle memory | Project-specific | No unmeasured number is claimed. |

Use OS credential stores, TLS 1.3, strict certificate validation, artifact signature/hash checks and authenticated bounded IPC. Primary text meets WCAG AA 4.5:1; 7:1 is the enhanced target. Controls use at least 44 px pointer targets and text scaling to 200%. Keyboard focus and screen-reader semantics are mandatory for GUI surfaces.

## Verification and release acceptance

- CI validates the machine profile, semantic tokens, text contrast and self-contained SVG.
- Add domain boundary, malformed-input, crash-recovery and permission tests to each changed native service.
- Add visual snapshots across themes, reduced motion and supported DPI scales for GUI surfaces.
- Do not promote performance targets to release gates before pinned-hardware measurement.
- Verify that host UI, browser shell, native shell and kernel capabilities remain explicitly separated.

**Current state:** the new CI job checks the contract artifacts. It does not certify a complete OS session, GPU compositor, shell extension set, cloud sync, performance target or accessibility conformance.
