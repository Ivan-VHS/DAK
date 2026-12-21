# DAK — System Core

**DAK** is an experimental x86_64 operating-system foundation. **Mora** is its single desktop shell and session centre. Kernel, native contracts, user-space services and host interfaces are separate execution layers; a browser or host desktop preview is never proof of a native kernel session.

## One system graph

```text
Boot / platform → DAK kernel → DABI64 + native contracts
                → user-space services → Mora shell
                                     ↘ first-party apps / utilities
                                     ↘ external workbenches via manifests
```

- **Boot/platform:** boot handoff, architecture setup, hardware discovery and early memory ownership.
- **Kernel:** CPU state, memory, interrupts, scheduling, processes, VFS, syscall dispatch and enforcement.
- **Native contracts:** DABI64, runtime, device, service and capability interfaces.
- **Services:** IPC, files, settings, network, packages, notifications and system lifecycle.
- **Mora:** home, catalogue, search, window/session presentation, settings and system overview.
- **Applications:** focused system apps, diagnostics and separately owned project workbenches.
- **DAKBridge:** a bounded compatibility/launch boundary for explicitly supported foreign applications and games.

## Compact component doctrine

DAKBoot validates handoff data and establishes early boot state. DAKKernel owns privileged mechanisms. DABI64 defines the stable 64-bit application/syscall boundary. The Capability Ledger grants and revokes explicit authority. Device Fabric owns device discovery and driver-binding contracts. Service Yard owns user-space service lifecycle and IPC. Mora presents only capabilities that are actually implemented. Workbenches are discovered through versioned manifests; they are not imported as private source.

## Desktop, applications and design

Mora is the only desktop centre; domain logic stays in each application. System apps cover files, settings, devices, network, packages, monitoring, security and recovery. Small utilities cover logs, processes, storage, terminal and diagnostics. Use the canonical black / white / yellow design tokens. Shared window chrome, navigation, dialogs, menus, focus, localization and lifecycle presentation belong to Mora. Every surface defines loading, empty, error, denied, unavailable, offline and recovery states.

## Authority and repository boundaries

Kernel code enforces privilege; services orchestrate; applications request capabilities. Every privileged request validates caller, capability, parameters and resource bounds. Cross-repository exchange uses versioned schemas and IPC, never private source imports. **Reaper** owns language/compiler semantics; **Pytyliki** supplies optional hardware evidence; **OPlague** owns supported host device/driver lifecycle; **VentuSample** owns audio/DSP. DAK owns the OS, kernel policy and integration boundary.

## Delivery and invariants

Keep boot, ABI, service and host tests separate. The first end-to-end slice is: reproducible QEMU boot → validated handoff → implemented DABI64 entry → one process and service → Mora surface gated by real capabilities. Track maturity explicitly as `specified`, `implemented`, `tested`, `integrated` or `release-verified`.

- OS identity is **DAK**.
- No privileged action without explicit capability enforcement.
- Early-boot and interrupt paths are bounded and allocation-safe.
- Host previews are never described as kernel features.
- ABI changes carry a versioned contract and conformance fixture.
- Release readiness requires target-specific build, tests and evidence.
