# Duck Language Platform Matrix v1

Product: Duck OS; desktop: Mora. Status: architecture_mapping_only. Policy language: Reaper. Native mechanism owner: Pytyliki. Implementation anchor: C11/C.

This matrix records the requested preferred language composition for 44 OS and desktop subsystems. It does not declare that every compiler, runtime, driver, ABI bridge or device is integrated. Repository ownership remains: Reaper owns OS policy and service orchestration; Pytyliki owns bounded hardware-facing mechanisms; Duck owns OS integration, contracts and enforcement.

## System layers

| Subsystem | Primary | Additional | Zone |
|---|---|---|---|
| Bootloader | Assembly | C | boot |
| CPU modes and context switching | Assembly | Reaper | kernel |
| HAL | C11 | Reaper | kernel |
| Monolithic kernel | Reaper | C11 | kernel |
| Microkernel components | Reaper | Rust | kernel |
| Scheduler | Reaper | C11 | kernel |
| Memory manager | Reaper | C11, Assembly | kernel |
| System calls | Reaper | Assembly | kernel |
| USB, PCIe, NVMe | C11 | Rust, Reaper | driver |
| GPU drivers | C | Rust, Assembly | driver |
| File systems | Reaper | C11 | kernel |
| Network stack | Reaper | Rust, C11 | kernel |
| Processes and services | Reaper | Rust, C++ | userspace |
| Compositor and Window Manager | C++ | Rust | desktop |
| Mora Desktop | C++ | Reaper | desktop |
| System utilities | Pytyliki | Reaper | host-tooling |
| Build and testing | Pytyliki | Python | host-tooling |
| Game runtime | C++ | Rust | userspace |
| AI infrastructure | C++ | Rust, Python | userspace |

## Desktop and GUI layers

| Subsystem | Primary | Additional | Zone |
|---|---|---|---|
| GPU abstraction layer | C11 | C++, Reaper | userspace |
| Display Manager | Rust | C11 | userspace |
| Graphics Renderer | C++ | Rust, Zig | userspace |
| 2D Rendering Engine | C++ | Rust | userspace |
| 3D Rendering Engine | C++ | Rust, Odin | userspace |
| Compositor | Rust | C++, C11 | desktop |
| Window Manager | Rust | Reaper, C++ | desktop |
| Desktop Shell Mora | Reaper | C++, TypeScript | desktop |
| Desktop Widgets | C++ | Reaper, QML | desktop |
| Animation Engine | C++ | Rust, Dart | userspace |
| Theme Engine | Reaper | TypeScript | desktop |
| Font Engine | C | C++ | userspace |
| Input Manager | C11 | Rust | kernel |
| Touchscreen Manager | C11 | Rust | driver |
| Accessibility Engine | C++ | Rust | userspace |
| Notification Center | Reaper | C++ | desktop |
| Settings Center | Reaper | C#, C++ | desktop |
| File Manager | C++ | Reaper | desktop |
| System Monitor | C11 | Rust | userspace |
| Application Launcher | Reaper | C++ | desktop |
| App SDK | Reaper | C, C++ | userspace |
| GUI scripting | Lua | Reaper | desktop |
| UI automation | Python | Reaper | host-tooling |
| Visual Effects | C++ | GLSL, Odin | userspace |
| 3D Desktop | C++ | Rust, Odin | desktop |

## Ownership and execution boundaries

- Reaper remains canonical for OS policy, service contracts and orchestration.
- Pytyliki remains owner of qualified native mechanisms, target-specific operations and hardware supervision.
- C11/C provides the concrete ABI and implementation anchor where required. Assembly is target- and calling-convention-specific.
- C++, Rust, Zig, Odin, Dart, QML, TypeScript, Lua, Python and C# require the exact user-space adapter or process boundary for each target. C# remains scoped to approved host interop.
- GLSL is GPU shader source, not a general-purpose CPU process language.

The C API in include/dak/polyglot/admission.h is pure admission policy. It does not spawn processes, invoke compilers, load modules, grant capabilities or touch hardware. Evidence flags must come from trusted DAK services, never imported source.

## Qualification gates

1. Inspection is the default for imported and unknown source.
2. External processes are limited to user-space, desktop and host tooling, with selected local toolchain, qualified supervisor, authenticated caller, explicit capability grant and resource limits.
3. In-process user-space integration requires a versioned adapter, semantic conformance, source maps, lifecycle/ownership/error mapping and resource tests.
4. Boot, kernel and driver code requires reviewed target-specific native builds, trusted signed artifacts, capability enforcement and architecture/firmware tests. No generated kernel hot-loading is implied.
5. Hardware support claims require exact architecture, firmware, boot protocol, device IDs, toolchain versions, image hashes and test reports.

## Build and verify

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python tools/validate_duck_language_platform_matrix.py --check
python -m unittest tests.test_duck_language_platform_matrix
```

Promote a row only when checked-in source, build and test evidence exist. Never promote a row because its language appears in this matrix.

