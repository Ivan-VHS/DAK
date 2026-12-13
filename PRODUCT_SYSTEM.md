# DAK — Complete Product System

## Product boundary

**DAK** is the operating-system project. Its primary user-facing application is **Mora**, the desktop shell and application center. Mora is the entry point to the DAK session; it is not a substitute for the kernel, service manager or native ABI. DAK owns boot, kernel, device/runtime contracts, session services, system applications and the native desktop.

## Canonical application stack

```text
Mora — desktop shell, launch center, settings and session overview
  ├─ First-party system applications
  ├─ Project workbenches and user applications
  └─ Small utilities and diagnostics
Application services — files, settings, notifications, package, session, IPC
User-space frameworks — UI toolkit, service client, storage and capability SDK
DAK system libraries — stable application and device-facing interfaces
Kernel services — process, scheduler, memory, VFS, IPC, security and drivers
Boot and platform layer — boot protocol, architecture bring-up and hardware
```

Every layer owns a narrow contract. UI code does not call kernel internals; applications request capabilities through user-space services; privileged work is mediated and auditable.

## Main application and app families

- **Mora** is the single desktop center: home, app catalogue, search, launch, task switching, notifications, settings and system status.
- **System applications** are first-party clients for files, settings, device management, network, software/package management, monitoring, backup/recovery and security. Each client uses the same service APIs and shared visual components.
- **Small applications** are focused tools (log viewer, process inspector, storage viewer, terminal, diagnostics and configuration helpers). Keep them separate only when they have a clear standalone workflow; otherwise expose them as Mora panels or commands.
- **Project workbenches** are optional integrations. Each keeps its own domain engine and publishes a versioned manifest; Mora may discover and present it but must not absorb its implementation.

## Visual and interaction system

Use the repository's canonical `design-system/` assets and the Ivan-VHS black / white / yellow visual language. Consume semantic tokens for page, surface, raised surface, text, muted text, border, focus, accent, warning and selection. Mora owns shared navigation, window chrome, menus, dialogs, icon sizing, spacing and keyboard behavior. System applications inherit the components rather than reimplementing them.

Every screen must define loading, empty, error, permission-denied, offline and recovery states. Prefer clear typography, restrained yellow emphasis, strong contrast, predictable focus order and reduced-motion support. Do not treat decorative mockups as functional native surfaces.

## Frameworks, contracts and runtime

- **Native UI framework:** shared Mora components and a stable application-host interface.
- **Service framework:** versioned IPC clients, capability checks, cancellation, timeouts and structured diagnostics.
- **Platform framework:** architecture-specific boot and device adapters behind stable kernel interfaces.
- **Application framework:** manifest validation, lifecycle, settings, localization and permissions.
- **Data framework:** versioned schemas, migrations, atomic writes and recovery receipts.

No application receives ambient kernel authority. A service must validate caller identity and capability on every privileged request. Cross-repository integration uses versioned files or IPC contracts, never direct imports of another repository's private implementation.

## Build, verification and completion

A layer is complete only when its contract, implementation, tests, documentation and release packaging agree. Verify boot and kernel invariants independently from host-side desktop previews. Verify Mora discovery with valid, invalid, duplicate and unsupported manifests. Verify keyboard navigation, scaling, contrast, localization, application crash recovery and denial paths.

Use explicit maturity states: `specified`, `implemented`, `tested`, `integrated`, `release-verified`. Do not mark a component complete because it has a directory, mock screen or manifest. The system reaches 100% only when every required feature has a passing acceptance test on its declared target and no unresolved release blocker.
