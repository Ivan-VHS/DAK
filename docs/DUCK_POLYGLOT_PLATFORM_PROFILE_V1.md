# Duck Polyglot Platform Profile v1

**Purpose:** give the Duck OS subsystem map one versioned language-ownership registry and one fail-closed way to report implementation maturity.  
**Repository:** \`Ivan-VHS/DAK\`  
**Status:** language allocation and qualification contract; not a declaration that every listed subsystem is implemented.

## Operating rules

1. **Duck remains one OS.** The component registry describes implementation boundaries inside one system graph; it does not create competing kernels, desktop shells or runtimes.
2. **Reaper owns system policy.** Reaper is the canonical system language for kernel policy, native service policy, application contracts and Mora shell orchestration. C11 and assembly remain the audited active bridge where a freestanding Reaper backend or boot/interrupt entry path is not yet available.
3. **Native boundaries stay native.** C11/Assembly own the small firmware, CPU-entry and ABI boundary. Rust/C/C++ are allowed only in explicitly bounded native modules with a documented ABI and build target. Their presence does not bypass the kernel capability model.
4. **Host tools are not kernel code.** Pytyliki is the preferred system utility/build orchestration surface. Python is restricted to host-side orchestration, analysis and UI automation; it is not introduced as a Duck kernel/runtime implementation or as a replacement for the existing native test suite.
5. **Mora is the only desktop shell.** Compositor, window manager, display and rendering modules are user-space components. They must not be linked into the kernel or impersonate a browser/host preview as a Duck-native session.
6. **No universal driver claim.** A source module or generic device class does not imply support for every vendor, chipset, firmware revision or peripheral. Qualification is per target and device matrix.

## Canonical language allocation

“Primary” is the intended implementation language for that module. “Additional” is permitted for a narrow bridge, backend, binding or specialized implementation; it is not an instruction to duplicate the module in every language.

| Component | Domain | Primary | Additional |
|---|---|---|---|
| Bootloader | Boot | Assembly | C |
| CPU modes and context switching | Kernel | Assembly | Reaper |
| HAL | Kernel | C11 | Reaper |
| Monolithic kernel | Kernel | Reaper | C11 |
| Microkernel components | Kernel | Reaper | Rust |
| Scheduler | Kernel | Reaper | C11 |
| Memory manager | Kernel | Reaper | C11, Assembly |
| System calls | Kernel | Reaper | Assembly |
| USB, PCIe and NVMe | Driver | C11 | Rust, Reaper |
| GPU drivers | Driver | C | Rust, Assembly |
| Filesystems | Kernel | Reaper | C11 |
| Network stack | Kernel | Reaper | Rust, C11 |
| Processes and services | User space | Reaper | Rust, C++ |
| Compositor | User space | Rust | C++, C11 |
| Window manager | User space | Rust | Reaper, C++ |
| Mora desktop | User space | C++ | Reaper |
| System utilities | User space | Pytyliki | Reaper |
| Build and test orchestration | Host tooling | Pytyliki | Python |
| Game runtime | User space | C++ | Rust |
| AI infrastructure | User space | C++ | Rust, Python |
| GPU abstraction layer | Driver boundary | C11 | C++, Reaper |
| Display manager | User space | Rust | C11 |
| Graphics renderer | User space | C++ | Rust, Zig |
| 2D rendering engine | User space | C++ | Rust |
| 3D rendering engine | User space | C++ | Rust, Odin |
| Mora desktop shell | User space | Reaper | C++, TypeScript |
| Desktop widgets | User space | C++ | Reaper, QML |
| Animation engine | User space | C++ | Rust, Dart |
| Theme engine | User space | Reaper | TypeScript |
| Font engine | User space | C | C++ |
| Input manager | User space | C11 | Rust |
| Touchscreen manager | User space | C11 | Rust |
| Accessibility engine | User space | C++ | Rust |
| Notification center | User space | Reaper | C++ |
| Settings center | User space | Reaper | C#, C++ |
| File manager | User space | C++ | Reaper |
| System monitor | User space | C11 | Rust |
| Application launcher | User space | Reaper | C++ |
| App SDK | User space | Reaper | C, C++ |
| GUI scripting | User space | Lua | Reaper |
| UI automation | Host tooling | Python | Reaper |
| Visual effects | User space | C++ | GLSL, Odin |
| 3D desktop | User space | C++ | Rust, Odin |

The top-level “Mora desktop” row describes the native desktop application/window surface. “Mora desktop shell” describes the Reaper-owned session, policy and orchestration layer. They are related but do not own duplicate session state.

## Qualification ladder

The C11 registry in \`foundation/platform_support.c\` describes the language allocation and evaluates target evidence. A component is not reported as available just because its directory or descriptor exists.

| Maturity | Minimum evidence required |
|---|---|
| \`specified\` | Versioned contract exists |
| \`host-tested\` | Contract, successful build and passing host tests |
| \`native-implemented\` | Contract, successful build and active native execution path |
| \`qemu-verified\` | Native path, QEMU test and negative/failure-path tests |
| \`hardware-qualified\` | QEMU evidence, passing device/firmware matrix and security review |

Every evaluation also checks the target architecture, ABI version and the requested CPU/device feature masks. Missing evidence or hardware features produce a negative result. Unknown architectures, stale ABI versions and malformed evidence fail closed.

The registry is deliberately an evidence gate, not a hardware detector, driver loader, privilege mechanism or signed attestation service. Only a trusted build/test/release pipeline may populate evidence records; the kernel capability ledger remains the authority for privileged actions.

## Current target boundaries

- Primary release target: x86_64 Intel/AMD, with BIOS/UEFI paths qualified separately.
- Elbrus/E2K: retained as a separate port target; no release support is implied until its toolchain, boot path, kernel, ABI and hardware tests pass.
- AArch64: not included in the current Duck release target profile.
- GPU, USB, PCIe, NVMe, Wi-Fi, audio and touchscreen support is device-specific. “GPU driver” or “USB” in the registry is a subsystem name, not a promise of universal compatibility.
- A browser preview, Qt host app, host test or parsed executable is not a kernel-launched native session or a running foreign application.

## Build and test

\`\`\`sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
\`\`\`

The \`dak_platform_support\` library is host-testable C11. Passing its tests validates registry integrity and evidence-gate behavior only; it does not promote any kernel, driver, graphics, AI or desktop subsystem to native/QEMU/hardware maturity.
