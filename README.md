![Ivan-VHS / DAK — Duck OS foundation](assets/ivan-vhs-brand.svg)

# DAK

**Duck OS begins at a verifiable boot boundary.**

DAK is the engineering repository for Duck OS: an x86_64 system foundation built in small, inspectable layers. It connects a tested Stage 1 boot path with Reaper-based policy contracts, a native host desktop and a federated source workflow—while keeping the kernel, host application and illustrative browser preview clearly separate.

**Best for:** systems developers and OS researchers who want to follow a real boot foundation as it grows, without mistaking a prototype for a finished daily-use operating system.

**Signature workflow:** `Boot → Verify → Extend`

- Validate the Limine handoff and Boot Info v1, install exception IDT entries for vectors 0–31 and allocate early 4 KiB physical frames.
- Exercise the declared x86_64 boot configurations in QEMU BIOS and UEFI.
- Keep host desktop features, reference policy contracts and future kernel services distinct from what Stage 1 actually runs.

[Boot foundation](boot/) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Pinned dependencies](DEPENDENCIES.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## Implementation status and evidence

The verified kernel scope is the x86_64 Stage 1 path: Limine handoff and Boot Info v1 validation, exception IDT entries for vectors 0–31, a monotonic bootstrap allocator for 4 KiB physical frames, and QEMU BIOS/UEFI boot checks. This is a boot foundation, not a usable kernel session.

The Qt 6 Widgets desktop is a native application hosted by the current operating system; it is not launched by the Stage 1 kernel. Reaper policy contracts are a reference layer and are not yet enforced by the kernel. The browser preview is illustrative and is not a kernel compositor.

| Area | Status | Boundary |
|---|---|---|
| x86_64 Stage 1 boot, Boot Info validation, exception IDT and bootstrap frame allocation | `DONE` | Verified in the declared QEMU BIOS/UEFI configurations only; not physical-hardware certification |
| Qt 6 host desktop, Reaper policy contracts and federated toolchain | `PARTIAL` | Host/reference layers; not a kernel-owned user session or native enforcement |
| Process isolation, scheduler, syscall ABI, page tables, filesystem, driver loading, networking and persistent user session | `MISSING` | Not provided by the current kernel stage |

`DONE` requires shipped code and relevant verification. `PARTIAL` means only the stated slice is delivered. `STUB` means placeholder behavior, `MISSING` means absent, and `DEPRECATED` means superseded. See [implementation status](docs/IMPLEMENTATION_STATUS.md), [boot image instructions](docs/BOOTABLE_IMAGE.md) and [pinned dependencies](DEPENDENCIES.md).

## The system, in layers

- **A real boot foundation.** The x86_64 Stage 1 path validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB memory frame and completes its current boot sequence. The path is exercised in QEMU with BIOS and UEFI configurations.
- **Reaper policy architecture.** A reference contract track defines 40 Core Subsystem MVP policy contracts. Native kernel enforcement is a separate engineering step.
- **A native desktop surface.** The Qt 6 Widgets DAK desktop provides host-managed windows and a local application catalogue. It runs as a host application; it is not yet launched by the Stage 1 kernel.
- **A browser reference.** The interactive local demo offers a convenient way to explore desktop concepts. Its illustrative resource and device values are not live system telemetry.
- **A federated toolchain.** Pinned source inputs and explicit build steps connect the project ecosystem while keeping provenance and boundaries visible.

## One architecture. Clearly separated realities.

DAK is an experimental system foundation, not yet a complete daily-driver operating system. The current kernel stage does not provide process isolation, a scheduler, a syscall ABI, a filesystem, driver loading, networking or a persistent user session. The desktop application and browser preview are separate from the booting kernel. These distinctions are intentional: the architecture advances through testable layers instead of claims that outrun implementation.

## Build the native desktop

**Requirements:** CMake, a C++ toolchain, Qt 6 Widgets and the dependencies described in the build documentation.

~~~sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

The desktop target is optional and is skipped when Qt 6 Widgets is unavailable.

## Explore DAK

[System documentation](docs/README.md) · [Repository layout and governance](docs/REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md) · [Pinned dependencies](DEPENDENCIES.md) · [Security policy](SECURITY.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [Architecture and engineering direction](docs/) · [Boot foundation](boot/) · [Federated source map](federation/repositories.v1.json)

The [browser reference preview](desktop/demo/index.html) can be launched locally. It illustrates interface concepts; it is not a kernel compositor.

## The DAK principle

Build the foundation before the spectacle. Keep policy separate from enforcement. Keep the host desktop distinct from the kernel. Make each capability earn its place through an explicit contract and a reproducible check.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports use the private route in [SECURITY.md](SECURITY.md); pinned build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md). The repository does not yet contain a root project license; select one before external redistribution.

