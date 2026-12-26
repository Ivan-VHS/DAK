# Duck — System Core

**Duck** is an experimental x86_64 operating system. **Mora** is its single desktop shell and session centre. Kernel, native contracts, user-space services and host interfaces are separate execution layers; a browser or host desktop preview is never proof of a native kernel session.

## One system graph

```text
Boot / platform → Duck kernel → DABI64 + native contracts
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
- **DuckBridge:** a bounded compatibility/launch boundary for explicitly supported foreign applications and games.

## Compact component doctrine

DuckBoot validates handoff data and establishes early boot state. DuckKernel owns privileged mechanisms. DABI64 defines the stable 64-bit application/syscall boundary. The Capability Ledger grants and revokes explicit authority. Device Fabric owns device discovery and driver-binding contracts. Service Yard owns user-space service lifecycle and IPC. Mora presents only capabilities that are actually implemented. Workbenches are discovered through versioned manifests; they are not imported as private source.

## Desktop, applications and design

Mora is the only desktop centre; domain logic stays in each application. System apps cover files, settings, devices, network, packages, monitoring, security and recovery. Small utilities cover logs, processes, storage, terminal and diagnostics. Use the canonical black / white / yellow design tokens. Shared window chrome, navigation, dialogs, menus, focus, localization and lifecycle presentation belong to Mora. Every surface defines loading, empty, error, denied, unavailable, offline and recovery states.

## Authority and repository boundaries

Kernel code enforces privilege; services orchestrate; applications request capabilities. Every privileged request validates caller, capability, parameters and resource bounds. Cross-repository exchange uses versioned schemas and IPC, never private source imports. **Reaper** owns language/compiler semantics; **Pytyliki** supplies optional hardware evidence; **OPlague** owns supported host device/driver lifecycle; **VentuSample** owns audio/DSP. Duck owns the OS, kernel policy and integration boundary.

## Delivery and invariants

Keep boot, ABI, service and host tests separate. The first end-to-end slice is: reproducible QEMU boot → validated handoff → implemented DABI64 entry → one process and service → Mora surface gated by real capabilities. Track maturity explicitly as `specified`, `implemented`, `tested`, `integrated` or `release-verified`.

- OS identity is **Duck**.
- No privileged action without explicit capability enforcement.
- Early-boot and interrupt paths are bounded and allocation-safe.
- Host previews are never described as kernel features.
- ABI changes carry a versioned contract and conformance fixture.
- Release readiness requires target-specific build, tests and evidence.


## Modular-monolith realization contract

Duck OS is one operating-system product composed through one canonical system graph. Kernel, DABI64/native contracts, user-space services, Mora and first-party applications form one coherent product; they are not independent OS implementations.

- Keep one authoritative kernel mechanism per responsibility, one stable DABI64 contract and one canonical user-space service model.
- Preserve execution and trust boundaries: freestanding kernel code, host tools, user-space services, drivers and compatibility adapters are separate layers even though they compose into one product. Do not flatten privilege boundaries to achieve a superficial monolith.
- Mora is the single desktop/session shell. Applications and utilities consume shared system services and manifests rather than reimplementing boot, storage, IPC, settings or window/session ownership.
- Keep foreign-application compatibility behind DuckBridge and explicit capability/ABI boundaries; it must not become a second native application runtime.
- Use the existing root CMake graph as the product composition point. Compile each native mechanism once and prevent bundled Reaper or adapter code from creating duplicate runtime/test ownership.
- Migrate in verified slices: boot/memory, syscall and ABI, services, compositor/session, then applications. Require boot, ABI, memory-safety, IPC and end-to-end session tests before retiring a legacy path.

A monolithization change is complete only when one Duck OS image and session use the same canonical kernel, service and desktop contracts, while kernel/user-space isolation remains intact.


## Runtime Capability Completion

Runtime Capability Completion (RCC) is the on-demand path for a Mora action whose user-space implementation is missing or incomplete. It resolves existing capabilities first, synthesizes missing contract details from verified UI/API/settings/device evidence, checks dependencies, target generation and actual device support, then prepares a bounded candidate in an isolated user-space workspace. Capability Broker and Capability Ledger remain the authority source; Reaper provides deterministic decisions; Service Yard and the Module Registry own lifecycle, health checks and rollback.

RCC does not turn a button click into permission to run arbitrary code. A candidate must pass schema, ABI, provenance, sandbox, tests, resource limits and rollback checks. Any additional authority requires an explicit grant and user approval. Activation uses a new module generation and an atomic registry switch; a failed health check restores the previous generation.

RCC v1 is user-space only. It cannot generate or hot-load kernel code, drivers, firmware, boot code, syscall handlers or ABI changes. Those changes remain on the reviewed source/build/sign/release path. See [Runtime Capability Completion v1](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) for the state machine, request schema, headphone example and implementation gates. The current patch adds a tested Reaper reference policy; it does not yet provide a live code generator, module loader or hardware-backed headphone controls.


## Runtime Capability Completion (RCC)

RCC is the on-demand completion plane shared by Duck's kernel, driver, service, shell, application, game and SDK layers. A user action may request a capability that is absent or only partially described. Duck captures the request, inspects installed providers, selects a layer-appropriate plan, stages generated code/configuration, verifies the artifact and ABI, rechecks authority, activates only the permitted extension type, resumes the original action and records the result.

The first executable vertical slice is in the native Mora audio panel. On click, the DAK C11 generator emits a reviewed headphone-settings extension. Mora invokes the configured C compiler as a child process without a shell, validates the module's ABI and descriptors, and attaches the settings to the current process. User preferences are persisted. A reboot is not needed for this user-space UI attachment.

RCC does not grant hardware capabilities by creating a control. Equalizer, ANC, spatial audio, sidetone and format settings remain preferences until an audio service and device driver advertise and enforce their matching provider capabilities. Kernel and driver completion follow their own signed, versioned, recoverable update paths; generated application code is never loaded into kernel space. See [RCC v1 architecture and acceptance criteria](docs/runtime/DUCK_RUNTIME_CAPABILITY_COMPLETION_V1.md).
