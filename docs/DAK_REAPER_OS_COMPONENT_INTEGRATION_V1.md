# DAK / Reaper OS component integration v1

**Input:** the Library list supplied on 2026-12-11.  
**Inventory size:** 1,853 top-level comma-delimited entries.  
**Policy:** `policy/specs/kernel/os_component_authority.rpr`.  
**Conformance:** `policy/tests/os_component_authority_tests.rpr`.

## Architecture decision

The source list is an OS-wide catalogue, not a list of 1,853 kernel functions. It includes privileged mechanisms, system services, desktop/session features, user applications, compatibility names from Windows/macOS/Linux and reusable UI controls. Treating the whole catalogue as ring-0 code would make the kernel larger, less isolated and less safe.

DAK remains the only authority that commits privileged machine state. Reaper supplies typed admission, ownership and lifecycle policy. A successful Reaper decision is explicitly `admit-policy-only`; it is not a syscall token, a capability, a hardware operation or proof that a native provider exists.

## Ownership model

| Owner layer | What belongs here | Kernel boundary |
|---|---|---|
| `kernel` | CPU/interrupt entry, physical/virtual memory, syscall enforcement, scheduler/context mechanisms, DMA and other privileged primitives | Native DAK provider; Reaper checks policy and bounds |
| `system-service` | VFS/storage, networking, device services, identity/security services, media service providers and other brokered OS services | Process isolation + DABI64 + capability leases; not UI/application code in ring 0 |
| `desktop-session` | Desktop, windows, workspaces, panel, dock, shell, notifications and compositor-facing session objects | User session and compositor service |
| `desktop-service` | Preferences, accessibility, device settings, session settings and management surfaces | User-space service; privileged changes require a brokered request |
| `application` / `userland-tool` | Calculators, viewers, editors, terminals, package clients, shell commands and administration tools | Ordinary user processes; their effects go through OS APIs |
| `ui_toolkit` | Buttons, checkboxes, sliders, dialogs, trees, tables, menus and other controls | UI library only; never kernel code |
| `compatibility` | Compatibility names and external platform conventions | Optional user-space adapters; not a promise to reproduce another OS |

The component inventory uses the original source order and stable IDs `OS-0001` through `OS-1853`. Commas inside parentheses, brackets and backtick literals remain part of the parent component, as in the supplied list. Repeated labels are retained as separate source entries rather than silently deduplicated.

## Reaper contract surface

`os_component_authority.rpr` provides:

- source-index and descriptor validation with explicit owner/domain/boundary consistency;
- kernel-effect admission requiring a running caller, a matching capability, a nonzero object generation and strict transfer bounds;
- service lifecycle admission that is restricted to the kernel supervisor and a bounded restart budget;
- explicit delegation of desktop, UI and application operations to user space;
- adapters to existing DAK memory, process, syscall, VFS and capability policies;
- a maturity register that prevents a catalogue or policy pass from being described as a native kernel implementation.

The companion conformance file tests positive, negative, stale-generation, capability-substitution, restart-budget and privilege-boundary cases. CI runs syntax checks and both Reaper execution engines.

## Native implementation gates

The current DAK repository still documents an early Stage 1 boot path. The following require native providers and emulator/hardware evidence before being promoted:

1. owned page-table/address-space lifecycle and fault-safe user-copy;
2. ring-3 entry/return, generation-bound process handles and DABI64 syscall enforcement;
3. APIC/timer integration, preemption and SMP run queues;
4. block queues, mount tree, filesystem operation tables and qualified filesystem drivers;
5. PCI/NIC discovery, DMA/IRQ ownership, packet I/O, sockets and timers;
6. MMIO/device broker, display/input services and kernel-supervised user session;
7. durable journal, package/update/recovery providers and service supervision.

Reaper policies do not replace native C11/assembly providers or make an unimplemented subsystem live. The host-native MORA app and browser shell are not evidence of a kernel compositor or user session.

## Validation

Run from the DAK repository with the pinned `ecosystem/Reaper` checkout:

```sh
PYTHONPATH="$PWD/ecosystem/Reaper" python -m reaper --check policy/specs/kernel/os_component_authority.rpr
PYTHONPATH="$PWD/ecosystem/Reaper" python -m reaper --check policy/tests/os_component_authority_tests.rpr
PYTHONPATH="$PWD/ecosystem/Reaper" python -m reaper policy/tests/os_component_authority_tests.rpr
PYTHONPATH="$PWD/ecosystem/Reaper" python -m reaper --engine vm policy/tests/os_component_authority_tests.rpr
```

The source tree and tests are intended to be CI-validated. Until a CI run passes, they are submitted implementation, not verified release evidence.
