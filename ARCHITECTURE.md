# DAK — System Core

**DAK** is an experimental x86_64 operating system. **Mora** is its single desktop shell and session centre. Kernel, native contracts, user-space services and host interfaces are separate execution layers; a browser or host desktop preview is never proof of a native kernel session.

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

Mora Pulse is the bounded C11 health and trend contract for the System Monitor: resource providers publish normalized samples, Service Yard adapters publish service heartbeats, and Mora consumes freshness-aware snapshots with an optional in-memory history ring. The aggregation core does not collect host/kernel metrics itself; providers and capability-checked IPC remain explicit integration work.

## Authority and repository boundaries

Kernel code enforces privilege; services orchestrate; applications request capabilities. Every privileged request validates caller, capability, parameters and resource bounds. Cross-repository exchange uses versioned schemas and IPC, never private source imports. **Reaper** owns language/compiler semantics; **Pytyliki** supplies optional hardware evidence; **OPlague** owns supported host device/driver lifecycle; **VentuSample** owns audio/DSP. DAK owns the OS, kernel policy and integration boundary.

## BAV security boundary

BAV is DAK's single security product. The freestanding kernel contains bounded IPv4/IPv6 stateless policy and E1000 RX/TX firewall gates, a PID/generation-bound capability broker with scheduler-exit revocation, boot-VFS open/write admission hooks and a bounded file-event journal. These are not yet production-wide protection: physical NIC binding awaits qualified DMA/IOMMU and an RX poll worker; the DABI64 ELF gate is a separate compiled source target, not the active Stage 1 process-entry path; authenticated BAV/Mora IPC is pending; and .bav activation remains fail-closed until a real signature provider, publisher trust store, signed-payload/parser binding and durable anti-rollback state are provisioned. Endpoint, repository, context and telemetry evidence remain separate. See [BAV Kernel Integration v1](docs/BAV_KERNEL_INTEGRATION_V1.md).


## Language implementation map

The versioned language ownership, current maturity and promotion gates for all 19 platform layers are recorded in [DAK language stack v1](docs/DUCK_LANGUAGE_STACK_V1.md). The native catalogue is exposed through `include/dak/platform/language_stack.h` and validated by the `duck-language-stack-contracts` CTest target. A language assignment is not proof of a complete compiler backend, driver or hardware-qualified subsystem.

## Delivery and invariants

Keep boot, ABI, service and host tests separate. The first end-to-end slice is: reproducible QEMU boot → validated handoff → implemented DABI64 entry → one process and service → Mora surface gated by real capabilities. Track maturity explicitly as `specified`, `implemented`, `tested`, `integrated` or `release-verified`.

- OS identity is **DAK**.
- No privileged action without explicit capability enforcement.
- Early-boot and interrupt paths are bounded and allocation-safe.
- Host previews are never described as kernel features.
- ABI changes carry a versioned contract and conformance fixture.
- Release readiness requires target-specific build, tests and evidence.


## Modular-monolith realization contract

DAK is one operating-system product composed through one canonical system graph. Kernel, DABI64/native contracts, user-space services, Mora and first-party applications form one coherent product; they are not independent OS implementations.

- Keep one authoritative kernel mechanism per responsibility, one stable DABI64 contract and one canonical user-space service model.
- Preserve execution and trust boundaries: freestanding kernel code, host tools, user-space services, drivers and compatibility adapters are separate layers even though they compose into one product. Do not flatten privilege boundaries to achieve a superficial monolith.
- Mora is the single desktop/session shell. Applications and utilities consume shared system services and manifests rather than reimplementing boot, storage, IPC, settings or window/session ownership.
- Keep foreign-application compatibility behind DAKBridge and explicit capability/ABI boundaries; it must not become a second native application runtime.
- Use the existing root CMake graph as the product composition point. Compile each native mechanism once and prevent bundled Reaper or adapter code from creating duplicate runtime/test ownership.
- Migrate in verified slices: boot/memory, syscall and ABI, services, compositor/session, then applications. Require boot, ABI, memory-safety, IPC and end-to-end session tests before retiring a legacy path.

A monolithization change is complete only when one DAK image and session use the same canonical kernel, service and desktop contracts, while kernel/user-space isolation remains intact.


## Runtime Capability Completion

Runtime Capability Completion (RCC) is the on-demand path for a Mora action whose user-space implementation is missing or incomplete. It resolves existing capabilities first, synthesizes missing contract details from verified UI/API/settings/device evidence, checks dependencies, target generation and actual device support, then prepares a bounded candidate in an isolated user-space workspace. Capability Broker and Capability Ledger remain the authority source; Reaper provides deterministic decisions; Service Yard and the Module Registry own lifecycle, health checks and rollback.

RCC does not turn a button click into permission to run arbitrary code. A candidate must pass schema, ABI, provenance, sandbox, tests, resource limits and rollback checks. Any additional authority requires an explicit grant and user approval. Activation uses a new module generation and an atomic registry switch; a failed health check restores the previous generation.

RCC v1 is user-space only. It cannot generate or hot-load kernel code, drivers, firmware, boot code, syscall handlers or ABI changes. Those changes remain on the reviewed source/build/sign/release path. See [Runtime Capability Completion v1](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) for the state machine and contracts, and [the headphone implementation addendum](docs/runtime/DUCK_RUNTIME_CAPABILITY_COMPLETION_V1.md) for the first Mora slice. The current DAK branch adds a fixed-template C11 generator, metadata validator, a Reaper admission policy and a Mora child-compiler/shared-library attachment path for profile-only headphone preferences. Broker-enforced capabilities, sandboxed generation, module health registry/rollback, live audio service integration and hardware-backed headphone operations remain separate implementation gates. The standalone [RCC Center v1](docs/runtime/DUCK_RCC_CENTER_V1.md) adds a local behavior journal, evidence-ranked Mora surface recommendations, a 43-row layer/language matrix (18 system layers + 25 graphics/GUI subsystems), toolchain discovery and proposal-only plan generation. It does not replace Cockos/audio surfaces or claim universal compiler, kernel, driver or hardware support.


## Implementation map and verification evidence

**Document status:** architecture reference for an experimental operating-system repository. Kernel, native ABI, user-space services and Mora have separate implementation and boot-verification states; no single repository-wide status implies a complete operating system.

| Concern | Implementation | Test or validation source |
|---|---|---|
| x86-64 address-space mechanics | [kernel/arch/x86_64/address_space.c](kernel/arch/x86_64/address_space.c), [kernel/src/memory.c](kernel/src/memory.c) | [kernel/vm/tests/test_dak_vm.c](kernel/vm/tests/test_dak_vm.c) |
| NVMe driver boundary | [kernel/drivers/nvme](kernel/drivers/nvme/) | [kernel/drivers/nvme/tests/test_nvme_controller.c](kernel/drivers/nvme/tests/test_nvme_controller.c) |
| Mora shell and desktop surface | [desktop-native](desktop-native/) | [desktop-native/tests/test_mora_shell.cpp](desktop-native/tests/test_mora_shell.cpp) |
| Native build composition | [CMakeLists.txt](CMakeLists.txt), [Makefile](Makefile) | Test targets and platform gates in the native build graph. |

The file paths were verified in the repository tree on 2026-12-30. This documentation edit did not run kernel, emulator, desktop or hardware tests. In particular, a host-side VM test does not prove a successful boot, and a successful native build does not prove that a bootable or installable operating-system image exists.

## Maturity and failure boundaries

| Layer | What counts as evidence | What must not be inferred |
|---|---|---|
| Boot handoff | Boot-protocol validation and an observed boot-stage result | Full kernel or userland readiness |
| Memory/VM | Focused mapping, permission, alignment and lifetime tests | Complete process isolation |
| DABI64/syscalls | ABI layout and syscall conformance at the stated privilege boundary | A complete user-space runtime |
| Drivers | Provider-specific probe and error-path evidence | Universal hardware support |
| Services and Mora | Host/native integration tests for the exact service path | A fully booted kernel session based only on a desktop preview |
| Release image | Reproducible image build plus emulator and supported-hardware evidence | Production stability on untested machines |

Invalid boot metadata, unmapped or incorrectly permissioned virtual ranges, ABI layout mismatches, missing device providers and failed user-space service startup must remain explicit failures. A failed stage must not be hidden by a host preview or a fallback that changes the execution layer.

The OS is named **Duck**; **DAK** is the repository/project identifier. Preserve that distinction in user-facing and technical documentation. Use the boot/runtime status records and CI evidence for the exact commit when changing any capability from specified or partial to verified.


## Boot-to-desktop state flow

```mermaid
flowchart TD
    A[Platform handoff] --> B[Validate boot metadata]
    B -->|invalid| X[Stop boot and retain diagnostic]
    B -->|valid| C[Initialize architecture and memory]
    C --> D[Initialize kernel services]
    D --> E[Expose DABI64 and user-space contracts]
    E --> F[Start required user-space services]
    F --> G[Start Mora session]
    G --> H[Expose applications and system tools]
    C -->|invariant failure| X
    D -->|required service unavailable| X
    E -->|ABI or loader failure| X
```

A desktop shell preview is not a transition through these kernel boot states. Record the exact stage, platform/emulator and commit for each boot or integration result.
