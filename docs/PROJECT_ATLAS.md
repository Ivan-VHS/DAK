# Project Atlas — DAK

> One system map from boot handoff to kernel, DABI64, native services and the desktop composition boundary.

**Mission.** Experimental x86_64 operating-system foundation with explicit boot, kernel, ABI, native services, compositor and host-side desktop boundaries.

## Start here

[README](README.md) · [Architecture](ARCHITECTURE.md) · [System Control Center](control-center/index.html) · [Component catalogue](control-center/catalog.json) · [Full-system roadmap](.architecture/full-system-roadmap.v1.json) · [Repository layout contract](.architecture/repository-layout.v1.json) · [CI](https://github.com/Ivan-VHS/DAK/actions)

## Boot-to-desktop architecture

Solid arrows show the intended native system path. The dashed line is deliberately different: Mora Native Desktop is a host-side Qt surface and is not evidence that the kernel has launched a native desktop session.

```mermaid
flowchart LR
    N0["Boot handoff"]
    N1["Kernel foundation"]
    N2["DABI64 boundary"]
    N3["Native services"]
    N4["Desktop shell"]
    N5["Compositor"]
    N6["Native verification"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
    N4 --> N5
    N5 --> N6
    H["Mora Native Desktop · host-side"] -. "operator / development surface" .-> N4
```

| Stage | Source | Responsibility |
|---|---|---|
| Boot handoff | [`native/boot/limine.conf`](native/boot/limine.conf) | Bootloader configuration and the first verifiable handoff. |
| Kernel foundation | [`native/kernel/src`](native/kernel/src) | Experimental x86_64 kernel source and early execution substrate. |
| DABI64 boundary | [`src/abi/dabi64.c`](src/abi/dabi64.c) | Native ABI contract between kernel-facing services and user-space execution. |
| Native services | [`native/services`](native/services) | System service layer and typed platform contracts. |
| Desktop shell | [`native/desktop/shell/main.c`](native/desktop/shell/main.c) | Native shell entry point; maturity remains separately tracked. |
| Compositor | [`native/desktop/compositor/main.c`](native/desktop/compositor/main.c) | Window composition surface and graphics integration boundary. |
| Native verification | [`native/tests`](native/tests) | Boot, kernel and platform smoke evidence. |

## Host and native surfaces

| Surface | Source | Boundary |
|---|---|---|
| Mora Native Desktop | [desktop-native/src/main.cpp](desktop-native/src/main.cpp) | Host-side Qt 6 operator and development surface. |
| Live image builder | [tools/build-live-image.sh](tools/build-live-image.sh) | Produces a bootable image candidate; image production alone is not boot evidence. |
| Native build | [native/CMakeLists.txt](native/CMakeLists.txt) | Build definition for native components. |
| Compatibility layer | [native/compat](native/compat) | Separate compatibility boundary with its own maturity and tests. |
| Security sandbox | [native/security](native/security) | Host-side sandbox foundation and security contracts. |

## Integration contracts

- Keep boot, kernel, ABI, service, shell and compositor boundaries separately testable.
- Do not infer successful boot from a successful host-side desktop build.
- Do not represent a host preview as a kernel-launched system session.
- Require explicit evidence for each claimed platform capability: build output, boot log, smoke result and the tested commit.
- Preserve fail-closed behavior for unknown ABI versions, unavailable drivers and unsupported hardware.

## Verification route

- [Control Center catalogue validator](control-center/validate.py)
- [Repository completeness verifier](tools/verify_repository_completeness.py)
- [Native build contract](native/CMakeLists.txt) · [Native tests](native/tests)
- [Boot and system evidence workflows](.github/workflows)
- [CI and recorded results](https://github.com/Ivan-VHS/DAK/actions)

The Atlas distinguishes architecture intent from demonstrated runtime state. A directory or roadmap entry is not proof that a kernel subsystem is complete.

---
*Atlas schema: v1 · Repository: `Ivan-VHS/DAK` · Updated: 2026-12-27*
