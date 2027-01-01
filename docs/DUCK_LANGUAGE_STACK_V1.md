# Duck language stack and layer integration contract v1

**Status:** versioned C11 catalogue covers 19 OS layers and 25 graphics/desktop subsystems (44 total); host tests verify IDs, language masks and evidence gates. This remains an integration contract, not a claim that every listed language backend or hardware driver is complete.

## Purpose

This contract makes language ownership machine-checkable across the 19 core Duck layers and 25 graphics/desktop subsystems. It prevents a language being named in a design table from being mistaken for a compiler, runtime, driver or boot-tested implementation.

The C API is in `include/dak/platform/language_stack.h`; both immutable catalogues live in `native/platform/language_stack/language_stack.c`, with regression tests in `native/platform/language_stack/tests/test_language_stack.c`. The original 19-entry API and IDs remain stable. The 25 additional entries use IDs 20-44 and the duck_desktop_stack_* API. The root CTest target `dak-language-catalogue-parity` compares its primary/supporting language masks with `foundation/layer_matrix.c` for all 19 layer IDs, preventing the evidence matrix and public catalogue from drifting apart.

## Language ownership

| Duck layer | Primary language(s) | Additional language(s) |
|---|---|---|
| Bootloader | Assembly | C |
| CPU modes and context switching | Assembly | Reaper |
| HAL | C11 | Reaper |
| Monolithic kernel | Reaper | C11 |
| Isolated kernel/user-space components | Reaper | Rust |
| Scheduler | Reaper | C11 |
| Memory manager | Reaper | C11, Assembly |
| System calls / DABI64 | Reaper | Assembly |
| USB, PCIe, NVMe | C11, Rust | Reaper |
| GPU drivers | C, Rust | Assembly |
| Filesystems | Reaper | C11 |
| Network stack | Reaper, Rust | C11 |
| Processes and services | Reaper, Rust | C++ |
| Compositor and Window Manager | C++ | Rust |
| Mora Desktop | C++ | Reaper |
| System utilities | Pytyliki | Reaper |
| Build and testing | Pytyliki | Python |
| Game runtime | C++, Rust | — |
| AI infrastructure | C++, Rust | Python |

The catalogue stores primary and additional languages as independent bitmasks. C and C11 are distinct identifiers. A layer may have multiple primary languages where the boundary genuinely requires more than one implementation language. In particular, GPU drivers use plain C plus Rust as their primary language allocation, with Assembly as an additional language; this is not interchangeable with a C11 assignment.


## Graphics and desktop subsystem language matrix

| Subsystem | Primary language | Additional languages |
|---|---|---|
| GPU abstraction layer | C11 | C++, Reaper |
| Display Manager | Rust | C11 |
| Graphics Renderer | C++ | Rust, Zig |
| 2D Rendering Engine | C++ | Rust |
| 3D Rendering Engine | C++ | Rust, Odin |
| Compositor | Rust | C++, C11 |
| Window Manager | Rust | Reaper, C++ |
| Desktop Shell Mora | Reaper | C++, TypeScript |
| Desktop Widgets | C++ | Reaper, QML |
| Animation Engine | C++ | Rust, Dart |
| Theme Engine | Reaper | TypeScript |
| Font Engine | C | C++ |
| Input Manager | C11 | Rust |
| Touchscreen Manager | C11 | Rust |
| Accessibility Engine | C++ | Rust |
| Notification Center | Reaper | C++ |
| Settings Center | Reaper | C#, C++ |
| File Manager | C++ | Reaper |
| System Monitor | C11 | Rust |
| Application Launcher | Reaper | C++ |
| App SDK | Reaper | C, C++ |
| GUI scripting | Lua | Reaper |
| UI automation | Python | Reaper |
| Visual Effects | C++ | GLSL, Odin |
| 3D Desktop | C++ | Rust, Odin |

The expanded language mask registers TypeScript, QML, C#, Zig, Odin, Dart, Lua and GLSL as stable catalogue identifiers. Their presence in this table records the desired implementation boundary only; it does not assert that their compilers, runtimes or in-process adapters are installed.


## Graphics and desktop subsystem language matrix

| Subsystem | Primary language | Additional languages |
|---|---|---|
| GPU abstraction layer | C11 | C++, Reaper |
| Display Manager | Rust | C11 |
| Graphics Renderer | C++ | Rust, Zig |
| 2D Rendering Engine | C++ | Rust |
| 3D Rendering Engine | C++ | Rust, Odin |
| Compositor | Rust | C++, C11 |
| Window Manager | Rust | Reaper, C++ |
| Desktop Shell Mora | Reaper | C++, TypeScript |
| Desktop Widgets | C++ | Reaper, QML |
| Animation Engine | C++ | Rust, Dart |
| Theme Engine | Reaper | TypeScript |
| Font Engine | C | C++ |
| Input Manager | C11 | Rust |
| Touchscreen Manager | C11 | Rust |
| Accessibility Engine | C++ | Rust |
| Notification Center | Reaper | C++ |
| Settings Center | Reaper | C#, C++ |
| File Manager | C++ | Reaper |
| System Monitor | C11 | Rust |
| Application Launcher | Reaper | C++ |
| App SDK | Reaper | C, C++ |
| GUI scripting | Lua | Reaper |
| UI automation | Python | Reaper |
| Visual Effects | C++ | GLSL, Odin |
| 3D Desktop | C++ | Rust, Odin |

The expanded language mask registers TypeScript, QML, C#, Zig, Odin, Dart, Lua and GLSL as stable catalogue identifiers. Their presence in this table records the desired implementation boundary only; it does not assert that their compilers, runtimes or in-process adapters are installed.

## Integration rules

1. **Reaper owns source semantics.** It is the canonical systems/application language and the policy/orchestration surface for Duck. The kernel may still use C11 and Assembly for mechanisms where a bounded, auditable ABI is required. A Reaper policy function is not a substitute for interrupt, paging, context-switch or syscall entry code.
2. **C11 owns narrow native mechanisms.** Boot structures, fixed-capacity registries, early memory primitives, ABI validators and freestanding code must remain bounded and testable without a hosted runtime.
3. **Rust is an explicit component boundary.** Rust code is not admitted by language label alone. Each Rust object must define its target, panic strategy, allocator assumptions, unwind policy, C ABI, ownership rules and build/test target.
4. **C++ belongs in user-space desktop and application layers.** It must not leak exceptions, RTTI assumptions or hosted-library dependencies into freestanding kernel targets. The current root native desktop target uses C++ only when explicitly enabled.
5. **Assembly is a minimal ABI mechanism.** Keep it limited to boot entry, interrupt/syscall stubs, CPU state transitions and measured architecture-specific primitives. Every entry must have a C/Reaper-facing contract and emulator tests.
6. **Pytyliki is a tooling/workbench layer.** It supplies host characterization and developer utilities; it is not a new kernel runtime. Python orchestrates builds/tests and stays outside privileged execution.
7. **No duplicate ownership.** Reaper owns the language/compiler semantics; Duck owns kernel and OS policy; Pytyliki owns host inspection; device backends own hardware-specific operations. Share versioned contracts, not private source trees or duplicate runtimes.

## Current evidence and boundaries

The catalogue maturity field has these meanings (the same scale applies to all 44 descriptors):

- `specified`: an ownership contract exists, but implementation evidence is not sufficient to claim a working subsystem.
- `policy-implemented`: policy, parser, ABI or bounded host-facing mechanism exists; the full target execution path is not proven.
- `host-tested`: a host-testable component and its tests exist; physical device support is not implied.
- `build-integrated`: the component is connected to a documented native build target; booted-system behavior is not implied.
- `hardware-qualified`: the exact device/firmware profile passed the required hardware test plan.
- `release-verified`: the declared release profile passed reproducible build, integration, recovery and qualification gates.

The initial catalogue intentionally does **not** mark any layer `hardware-qualified` or `release-verified`. Some known examples:

- The x86_64 kernel consumes a Limine handoff, but Limine is an external bootloader.
- Reaper contains scheduler, storage, network, process and service policy programs. The reference runtime and native AOT compiler do not yet provide full source-language/kernel parity.
- DABI64 and native Reaper system adapters exist, but this is not proof that every syscall is dispatched and capability-checked by the booted kernel.
- Input/HID protocol logic is not an xHCI driver. A PCI device registry is not PCIe/NVMe support.
- The GPU runtime and recovery guard are host-testable policy layers. They are not a vendor GPU driver, MMIO implementation or qualified TDR recovery path.
- The network firewall and UDP socket policy are not a NIC packet datapath.
- The RAM-VFS/path policy is not persistent on-disk filesystem support.
- Mora/browser previews are not proof of a booted native compositor session. The kernel bootstrap currently reports that compositor and input providers are not connected.
- The existing game engine is a host core; it does not make a full game runtime available from the booted desktop.
- AI inference is a bounded user-space integration concern. It must not receive kernel authority or bypass the capability ledger.

Each entry in the C catalogue carries both a concise evidence note and a concrete promotion gate. Consumers must preserve those notes when surfacing feature availability.

## Build and test

The contract is a normal C11 target in the root CMake graph:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target duck_language_stack_tests --parallel
ctest --test-dir build -R duck-language-stack-contracts --output-on-failure
~~~

The test suite checks all 19 OS-layer entries and 25 graphics/desktop entries, exact language masks, contiguous/unique IDs, ABI/version/size fields, invalid descriptors and the hardware-qualification gate.

## Promotion policy

A layer cannot be promoted just because a source file was added. Promotion requires all of the following for a declared target:

- the primary toolchain is pinned and reproducibly invoked;
- supplementary language boundaries have a stable ABI and one owner;
- native mechanisms are linked into the real target build, not only host test binaries;
- positive, negative, fuzz/boundary and recovery tests pass;
- QEMU/virtual-device results are recorded separately from real hardware evidence;
- the capability and privilege boundary is enforced by the running kernel/service path;
- Mora exposes the feature only when the live provider reports it as available.

A missing compiler, driver, firmware capability or device must result in a typed `unavailable` state. Do not silently replace real hardware support with a mock and report success.

## Catalogue extension and ABI stability

The original 19 layer IDs remain unchanged. The 25 graphics/Mora IDs are appended as IDs 20–44; the `DuckLayerDescriptorV1` memory layout and ABI version remain unchanged. The language-mask enum is extended additively with eight identifiers (Zig, Odin, GLSL, Dart, TypeScript, QML, C# and Lua). Consumers must continue to reject unknown mask bits.

All 25 newly added graphics/Mora entries start at `specified`. Existing sources for a host-side desktop, browser preview, design token or GPU runtime are not automatically proof of a native Duck session. Promote each entry only when its own source, tests, integration and target evidence satisfy the gates recorded in the C catalogue.

The catalogue is a language and ownership contract, not an implementation generator. It does not create toolchains, make foreign code executable, supply drivers, switch the kernel architecture or guarantee compatibility with arbitrary hardware.
