# DAK OS — Reaper component and subsystem integration v1

**Target:** DAK x86_64 operating-system foundation  
**Policy language:** Reaper `.rpr`  
**Upstream language/toolchain:** `Ivan-VHS/Reaper` Git submodule at `ecosystem/Reaper`  
**Status:** DAK-owned catalog and reference policy contracts added; native provider implementation remains separately gated.

## What was added

The supplied OS inventory is preserved as **2,477 catalog rows** with stable IDs `DAKOS-C0001` … `DAKOS-C2477`. Each row contains its stable ID, a provisional routing hint and the original Russian label. The inventory is a requirements catalogue, not a list of completed features. Routing hints are generated for navigation and must be reviewed before being used as engineering ownership.

| Path | Purpose |
|---|---|
| `policy/specs/os/component_catalog.rpr` | Full 2,477-entry inventory, stable IDs, lookup, validation and per-domain counts |
| `policy/specs/os/system_architecture.rpr` | Fourteen subsystem owners, current maturity, component routing and fail-closed effect admission |
| `policy/specs/os/session_gate.rpr` | Required native providers for a complete user session |
| `policy/tests/os_system_contract_tests.rpr` | Positive and negative catalogue, authority and session-readiness fixtures |

## Subsystem ownership

| Domain | Intended implementation area | Current evidence boundary |
|---|---|---|
| Desktop UI | `mora/`, `desktop-native/`, later kernel compositor | MORA is a host-native/browser surface, not a kernel desktop session |
| Filesystem/storage | kernel VFS, block layer and storage services | Bounded RAM VFS exists; general block-backed filesystem and durable writes remain incomplete |
| System settings | MORA preferences and future native settings service | Host preferences do not change privileged kernel/device state |
| Identity/security | native security core, capability ledger and trust services | Boot capability ledger exists; process/DABI64 enforcement and production trust providers remain incomplete |
| Kernel runtime | `kernel/`, `foundation/`, `policy/specs/kernel/` | Stage 1 boot and early frame allocation exist; full VM/process/syscall runtime remains incomplete |
| Process/services | scheduler, process manager, IPC and service supervisor | Reaper policies are not a full scheduler or process runtime |
| Hardware/drivers | device broker and kernel driver domains | Descriptors/policy exist; discovery, isolated loading and DMA/IRQ enforcement remain incomplete |
| Networking | native NIC/transport/socket services and network policy | Policy contracts are not a working NIC or complete TCP/IP stack |
| Accessibility/input | MORA and future kernel input/accessibility services | Requirements exist; full native input and assistive stack are not qualified |
| Media I/O | native audio/video and device services | Visual panels are not audio/video device services |
| Deployment/recovery | boot image, installer, update and recovery services | Experimental Stage 1 ISO exists; installer and transactional recovery remain incomplete |
| Terminal/tooling | host tools and future user-space Reaper shell | Host tooling is not a kernel terminal/session |
| Virtualization/runtime | host compatibility adapters and future isolation services | Host compatibility inspection does not provide kernel virtualization or process isolation |
| System management | administration, diagnostics, event and telemetry services | Policy/host surfaces do not prove live privileged management |

The 14 routing domains correspond to component labels from the supplied catalogue. A routing hint does not alter a subsystem's maturity.

## Runtime and authority rules

- Reaper remains the single source of language semantics. DAK stores DAK-owned `.rpr` policy modules and consumes the upstream Reaper toolchain through the existing submodule.
- No implicit filesystem, network, clock, hardware or process effects are added to ordinary Reaper expressions.
- An effect-admission result checks a caller-supplied grant set, object generation, resource reservation and provider state. Its strongest result is still labelled `policy-only`; it does not call a syscall, driver or host API.
- The session gate requires process, DABI64, VFS, IPC, service supervision, authentication, input and compositor providers. Even when the input record says all are ready, the result explicitly says that no session was launched.
- A policy pass is not native enforcement. Native provider readiness must be derived from authenticated kernel/service state, not a user-controlled boolean or catalogue row.

## CI verification

The DAK Reaper workflow now syntax-checks the new policy directory and executes the test module through both the tree-walk reference engine and the Reaper VM. CI results, not this document, determine whether those checks pass on the branch.

## Next native gates

1. Reconcile every routing hint against actual source ownership and the Reaper 666 stable-function registry.
2. Complete process identity, per-process address spaces and DABI64 syscall enforcement.
3. Complete a reusable VM/page-table lifecycle, interrupt/timer delivery and scheduler.
4. Add generation-bound IPC/service supervision and persistent VFS/block storage.
5. Add device discovery, DMA/IRQ broker, network, graphics/input and audio providers.
6. Connect MORA/session launch only after the kernel can supervise real user processes.

No driver, hardware operation, system call, filesystem effect, user session, native compiler parity or production security feature is claimed by this increment.
