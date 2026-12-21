# DAK Desktop Kernel Services v1

**Owner:** DAK kernel  
**Policy/runtime language:** Reaper  
**Native target:** x86_64 freestanding kernel  
**Feature inventory:** 130 stable IDs  
**Status:** Reaper admission contracts and a freestanding native service router are implemented. Device/UI service providers remain explicitly gated until their driver or native service is registered.

## Architecture

The implementation has three layers:

1. `kernel/reaper-heritage/desktop_feature_catalog.rpr` defines the stable feature IDs, owning service, capability and provider maturity for all 130 requested entries.
2. `kernel/reaper-heritage/desktop_service_runtime.rpr` validates trusted principal snapshots, bounded requests, event sequence numbers, provider state transitions and fail-closed admission.
3. `native/kernel/src/desktop_services.c` is a fixed-capacity, allocation-free kernel dispatch registry compiled into the x86_64 kernel image. Providers are registered by kernel code, feature IDs are routed to one of eight service domains, and the dispatcher checks the active session, process generation, capability and payload bounds before invoking a provider.

## Stable service ranges

| Service | Feature IDs | Scope |
|---|---:|---|
| shell | 1–20 | Desktop, launch surface, navigation, notifications and session lock |
| window | 21–35 | Window lifecycle, controls, dialogs, layout and switching |
| filesystem | 36–55 | File namespace, mounts, metadata, permissions, clipboard and dialogs |
| settings | 56–75 | Configuration, display, audio, network, accounts, locale and accessibility |
| security | 76–90 | Updates, threat protection, firewall, credentials, audit and recovery |
| administration | 91–110 | Processes, services, scheduling, resource/device/package administration and diagnostics |
| devices | 111–129 | Input, USB, print, scan, camera, microphone, display, Bluetooth, network and media |
| power | 130 | Shutdown, restart, sleep and hibernation entry points |

## Kernel guarantees

- No heap allocation in the service registry.
- Exactly eight provider slots; one provider per service domain.
- A provider must declare its ABI version, structure size, supported capabilities and payload limit.
- Unknown feature IDs, stale/empty process identities, inactive sessions, missing capabilities, oversized payloads, interrupt-context calls and unregistered providers are rejected before dispatch.
- The kernel—not an application request—supplies the principal and its capability set.
- The router passes only kernel-validated buffers; syscall copy-in/copy-out and user pointer validation remain the syscall boundary's responsibility.
- Registration and dispatch are serialized by the caller until the scheduler/locking layer is available.
- Providers may not retain request buffers after the dispatch callback returns.

## Maturity boundary

The router and policy contracts are implemented and compiled into the early kernel image. This does **not** claim that all 130 user-visible functions, device drivers, persistent storage operations, authentication methods, a complete compositor, network stack or power-controller backends are already present. Those effects become available only after a matching native provider has been registered and passes its own hardware/service tests. At this bring-up stage the registry starts with zero providers and safely reports that feature calls are unavailable.

## Verification

- `native/tests/test_desktop_services.c`: router registration, domain mapping, capability checks, identity/session validation, payload bounds, provider output bounds and fail-closed states.
- `kernel/reaper-heritage/desktop_service_tests.rpr`: complete 130-ID catalogue, ownership ranges, principal admission, request/event validation and provider lifecycle; run on both Reaper reference and VM engines.
- `native/kernel/Makefile`: compiles the router into `kernel.elf`.
