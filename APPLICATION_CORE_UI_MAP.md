# Duck OS — Application Core & Mora UI Reachability Map

## Product boundary

**One product:** Duck OS.  
**Repository:** `Ivan-VHS/DAK`.  
**Single desktop/session centre:** Mora.  
**System core:** boot platform, kernel, DABI64, capability/device fabric and service runtime.

Duck OS is one coherent operating-system product with separate execution layers. “One application” means one release, one platform contract and one Mora desktop—not moving user-space applications into the kernel.

## Platform kernel and application shell

The OS kernel owns memory, interrupts, scheduling, processes, VFS and syscalls. DABI64 is the stable user-space ABI. Services own IPC, settings, files, network, packages and lifecycle. Mora owns the native desktop session, app catalogue, windows, workspaces, launch flow and system control surfaces.

## Mora UI map

| System area | Main Mora destination | Required reachable actions |
|---|---|---|
| Application Catalogue | Launcher / Search | Discover and launch every integrated first-party app |
| Windows and Workspaces | Desktop / Window Manager | Open, focus, move, resize, group and restore windows |
| System Overview | Control Center | Inspect release, runtime, device and performance status |
| Devices and Drivers | Device Center | Inspect devices, driver evidence and capability availability |
| Files and Storage | File Workbench | Browse files, inspect executables/archives and verify integrity |
| Security | Security Center | Inspect policy, permissions and security posture |
| Virtualization | Virtualization Lab | Inspect supported virtual-machine/container capabilities |
| Gaming | Gaming Center / DuckBridge | Discover installed games and launch through approved compatibility adapters |
| Settings and Profiles | Settings | Configure display, accessibility, theme, input and local Mora profiles |
| Services and Boot | System / Runtime | Inspect boot, services, logs and health; gate privileged changes |
| Developer Tools | Workbench | Inspect logs, package/build receipts and diagnostics |

## Reachability contract

Every implemented system service must be reachable through a user-facing Mora application or a clearly identified system panel. Every launchable app must have a catalogue record, lifecycle state, permission declaration and route. Kernel-only mechanisms are surfaced through safe system controls and diagnostics; they are not exposed as arbitrary kernel mutation buttons.

## Native and safety rules

- Mora remains the single native desktop shell. Keep Qt Widgets/QML only for bounded native shell surfaces.
- Remove HTML/CSS/JavaScript runtime surfaces and replace their user-facing behavior with native modules; JavaScript may remain only in non-runtime developer tooling where required.
- Preserve DABI64 and privilege boundaries. Never move user-space application code into the kernel to satisfy a superficial monolith goal.
- A missing app service must be visibly marked unavailable—not launched as a browser preview or presented as complete.

## Completion gate

Audit every syscall/service/driver capability and every first-party app manifest against a Mora route. Require source-backed status, explicit permissions, focus/keyboard/accessibility coverage, launch/close/recovery tests and a complete native OS release graph.