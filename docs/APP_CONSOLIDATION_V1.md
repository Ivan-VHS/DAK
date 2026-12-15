# DAK — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This file records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

DAK is an experimental x86_64 operating-system foundation. The product must present boot, kernel contracts, host-native desktop, browser shell and mobile PWA as related but separately qualified surfaces.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Boot and firmware boundary:** Limine handoff, Boot Info validation and freestanding early boot remain isolated from hosted tooling.
- **Native foundation:** C11 platform contracts own the tested low-level mechanisms; freestanding kernel targets cannot import hosted libraries.
- **Policy and orchestration:** Reaper owns portable system policy and deterministic startup decisions; policy execution is not native kernel enforcement.
- **Host surfaces:** MORA Qt desktop, browser desktop and mobile PWA share product navigation and design contracts but have independent host lifecycles.
- **Services and integrations:** Native services, initramfs, driver descriptors, capability and telemetry adapters are registered by explicit manifests and maturity.
- **Evidence:** Boot logs, test results, QEMU profiles and capability matrices qualify each specific target.

## Canonical user workflows

1. Build and validate the selected boot profile before composing a boot image.
2. Execute the experimental stage-0 path and retain boot/audit evidence.
3. Expose only verified native contracts to host services through explicit ABI adapters.
4. Launch MORA host desktop, browser shell or mobile PWA as separate application targets.
5. Promote a kernel capability only after native implementation, target-specific tests and recovery behavior exist.

## Shared contracts

- Keep firmware handoff, freestanding kernel, native service and host UI contracts separate.
- Use versioned Boot Info, ABI, manifest and capability records; reject unknown versions and malformed ranges.
- Reaper policy must not be presented as kernel enforcement until native code consumes and verifies it.
- All app surfaces read the same app catalogue metadata but cannot imply the kernel is booted or privileged.
- Use explicit capability grants, scope, generation, revocation and audit records for privileged boundaries.

## Entry points

- `make -C native kernel initramfs test` — native kernel/test path.
- Root CMake build and CTest — native contract libraries.
- `npm test` — browser shell tests.
- `python -m http.server 4173 --bind 127.0.0.1` — browser shell host.
- `python -m http.server 8000` — mobile PWA host.

## State and lifecycle

Boot state is volatile and phase-ordered. Build artifacts and release manifests are immutable and digest-bound. Desktop/browser/mobile preferences remain user-space state. Never share mutable state between kernel and host application layers without a versioned IPC contract.

## Error and diagnostic contract

Use stage-qualified boot diagnostics with source subsystem, phase, address/range context, error code and recovery disposition. Distinguish unsupported hardware, invalid handoff, resource exhaustion, policy rejection and host UI failure.

## Security and side-effect boundary

Fail closed on boot metadata, ranges, archives, manifests and IPC. No tests may install drivers, modify firmware, weaken host security or execute arbitrary package payloads. Privileged actions require an explicit native capability and recovery contract.

## Verification baseline

- `make -C native kernel initramfs test`
- `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`
- `cmake --build build --parallel`
- `ctest --test-dir build --output-on-failure`
- `npm test`
- Targeted QEMU boot smoke tests on the exact documented machine profile.

## Explicit non-goals and unqualified capabilities

- A complete general-purpose kernel or user-space session.
- A fully integrated process scheduler, syscall ABI, VFS or device/driver stack unless native implementation and tests say so.
- Equating the Qt/browser/mobile shell with the kernel compositor.
- Native enforcement inferred from Reaper reference policy.

## Implementation sequence

1. Create one versioned system application catalogue for boot tools, services and host surfaces with owner, target and maturity metadata.
2. Wire the existing launcher surfaces to this catalogue without sharing privileged execution paths.
3. Unify diagnostics and evidence IDs across boot, native services and host UI while preserving target-specific detail.
4. Add lifecycle tests for startup ordering, failed stage recovery, service dependencies and shell launch.
5. Promote one capability slice at a time only after native implementation, QEMU evidence and recovery tests pass.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at module and end-to-end workflow boundaries, and documentation tied to actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
