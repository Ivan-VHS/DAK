# DAK — x86_64 operating system, kernel and MORA desktop

> An independently built operating-system foundation with a verifiable x86_64 boot path, host-native MORA desktop and explicit boundaries between working code and planned system services.

[![DAK CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

DAK is an x86_64 operating-system project for developers exploring kernel foundations, native desktop integration, system policy and a local-first workstation shell. It keeps the bootable kernel path separate from host applications so that a successful desktop build is never presented as proof of kernel functionality.

<p align="center"><img src="assets/readme/screenshots/workbench-preview.svg" alt="DAK System Control Center and MORA desktop interface concept in the Ivan-VHS black, white and yellow visual system" width="100%"></p>

<sub>Interface concept, not a live desktop capture. The panels describe intended product surfaces and do not certify that every displayed service or capability is shipped.</sub>

## Quick Start

**Requirements:** Python 3, Node.js 18+ for repository tests, and a modern browser.

Run the checked-in MORA browser shell from the repository root:

~~~sh
python -m http.server 8765 --bind 127.0.0.1
~~~

Open http://127.0.0.1:8765/ in your browser. Stop the local server with Ctrl+C.

Run the repository's JavaScript test suite:

~~~sh
npm test
~~~

The browser shell is a host-side reference interface. It does not boot the kernel, execute external commands or provide privileged hardware access.

## Key Features

- **x86_64 Stage 1 boot foundation:** Limine handoff validation, Boot Info v1 checks, early 4 KiB frame allocation and a serial boot marker.
- **Kernel architecture:** owned interrupt tables, GDT/TSS bootstrap structures, exception stacks and separately tested low-level contracts.
- **MORA desktop:** a host-native Qt 6 application and browser reference shell, with explicit ownership between host windows and kernel services.
- **Reaper policy modules:** deterministic system-policy contracts for startup, memory, scheduling, IPC and service boundaries.
- **Native capability ledger:** generation-bound grants, quota reservation, delegation attenuation and revocation contracts.
- **Release engineering:** pinned ecosystem sources, checksums, host-tool builds and QEMU BIOS/UEFI boot verification.

## Usage and Development

Build the native MORA host target when the Qt 6 toolchain is available:

~~~sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target dak_mora_native --parallel
~~~

Run the repository's Node.js checks:

~~~sh
npm test
~~~

For a kernel or release-image task, start with [the implementation status](docs/IMPLEMENTATION_STATUS.md), [kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) and [release edition](docs/RELEASE_EDITION.md). The release pipeline is a source-and-tools preview, not a complete installable desktop operating system.

## Architecture and Guarantees

The boot path and the desktop shell are separate execution domains:

~~~text
Firmware → Limine → x86_64 Stage 1 → Boot Info validation
                                      → early frame allocation
                                      → DAK_BOOT_OK → halt

Host OS → MORA desktop → local workbench panels
                      → documentation and build guidance
~~~

**Current kernel boundary:** Stage 1 validates the firmware handoff, allocates and clears an early frame, emits DAK_BOOT_OK stage=1 and halts. It does not start a user session, MORA, Reaper, services or applications.

**Current desktop boundary:** native MORA windows are managed by the host operating system. The browser shell is a local reference interface. Neither should be described as the DAK kernel compositor.

## Verification Status

The badges above track the latest workflow status on main. At the latest checked run on 2026-12-08, DAK CI and CodeQL were failing; inspect the linked logs before treating a build, kernel layer or security scan as verified:

- [Latest DAK CI run](https://github.com/Ivan-VHS/DAK/actions/runs/47994504346)
- [Latest CodeQL run](https://github.com/Ivan-VHS/DAK/actions/runs/47994504487)

Do not infer kernel readiness from host tests, reference-runtime policy tests or a successful browser preview.

## Roadmap

- [x] Limine x86_64 Stage 1 handoff and early frame allocation.
- [x] Host-native MORA desktop foundation and browser reference shell.
- [x] Versioned system-policy contracts and native capability-ledger foundation.
- [ ] Passing, reproducible mainline CI and native build verification.
- [ ] Process model, scheduler, syscall boundary, virtual memory and filesystem.
- [ ] Kernel-owned device, graphics, audio, package, service and recovery providers.
- [ ] A complete installable system image with hardware qualification.

## Documentation

- [Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [MORA desktop](docs/DAK_DESKTOP.md) · [Release edition](docs/RELEASE_EDITION.md)
- [System services](docs/DAK_SYSTEM_SERVICES_V1.md) · [Source ownership](docs/OS_SOURCE_OWNERSHIP_V1.md)

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing kernel contracts, boot code, desktop ownership or release evidence. Changes must include focused tests and must preserve the distinction between host-side behavior and kernel enforcement. Report vulnerabilities through [SECURITY.md](SECURITY.md).

## License

DAK is distributed under the license in [LICENSE](LICENSE). Third-party components retain their own license and attribution notices.