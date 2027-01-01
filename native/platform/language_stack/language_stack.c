#include "dak/platform/language_stack.h"

#define DESCRIPTOR(id_, name_, primary_, additional_, maturity_, evidence_, gate_) \
    { \
        DUCK_LANGUAGE_STACK_ABI_VERSION, \
        (uint32_t)sizeof(DuckLayerDescriptorV1), \
        (uint32_t)(id_), \
        (uint32_t)(primary_), \
        (uint32_t)(additional_), \
        (uint32_t)(maturity_), \
        (name_), \
        (evidence_), \
        (gate_) \
    }

static const DuckLayerDescriptorV1 duck_layers[DUCK_LANGUAGE_STACK_LAYER_COUNT] = {
    DESCRIPTOR(
        DUCK_LAYER_BOOTLOADER, "Bootloader",
        DUCK_LANG_ASSEMBLY, DUCK_LANG_C,
        DUCK_LAYER_BUILD_INTEGRATED,
        "The native x86_64 image consumes the Limine boot handoff; the bootloader itself remains an external, versioned component.",
        "Qualify each firmware/boot protocol path independently; test handoff validation, memory-map ownership and recovery in QEMU."
    ),
    DESCRIPTOR(
        DUCK_LAYER_CPU_CONTEXT, "CPU modes and context switching",
        DUCK_LANG_ASSEMBLY, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "The language/ownership contract is recorded; this descriptor does not claim that every privilege transition or context-switch path is linked.",
        "Require audited entry/exit stubs, ABI-preserving save/restore tests, interrupt nesting tests and QEMU execution before promotion."
    ),
    DESCRIPTOR(
        DUCK_LAYER_HAL, "Hardware abstraction layer",
        DUCK_LANG_C11, DUCK_LANG_REAPER,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "C11 device/input registries and bounded host-facing hardware contracts exist; Reaper describes policy and system operations.",
        "A device is available only when a concrete bus driver, resource ownership, interrupt/DMA policy and device-specific tests are connected."
    ),
    DESCRIPTOR(
        DUCK_LAYER_MONOLITHIC_KERNEL, "Monolithic kernel",
        DUCK_LANG_REAPER, DUCK_LANG_C11,
        DUCK_LAYER_BUILD_INTEGRATED,
        "A native x86_64 kernel bring-up target and three Reaper system-program sources are present in the repository build graph.",
        "Do not equate a kernel image or policy module with a complete OS; qualify privilege transitions, scheduler, VM, syscalls, drivers and user session together."
    ),
    DESCRIPTOR(
        DUCK_LAYER_MICROKERNEL_COMPONENTS, "Isolated kernel and user-space components",
        DUCK_LANG_REAPER, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "Isolation is an architectural boundary inside the Duck modular monolith, not a second kernel implementation.",
        "Add Rust only as a separately built, audited component with an explicit C/DABI64 boundary; prove IPC isolation and lifecycle before integration."
    ),
    DESCRIPTOR(
        DUCK_LAYER_SCHEDULER, "Scheduler",
        DUCK_LANG_REAPER, DUCK_LANG_C11,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper contains bounded process-record validation and scheduling policy; native execution/switching remains a separate kernel gate.",
        "Require runnable/waiting state transitions, preemption, timer source, priority policy, starvation tests and real context switching."
    ),
    DESCRIPTOR(
        DUCK_LAYER_MEMORY_MANAGER, "Memory manager",
        DUCK_LANG_REAPER, DUCK_LANG_C11 | DUCK_LANG_ASSEMBLY,
        DUCK_LAYER_HOST_TESTED,
        "The repository contains C11 frame-allocation and memory bring-up code plus Reaper allocation policy.",
        "Qualify paging, address-space isolation, page faults, kernel/user mappings, reclamation and SMP safety on the target."
    ),
    DESCRIPTOR(
        DUCK_LAYER_SYSCALLS, "System-call and DABI64 boundary",
        DUCK_LANG_REAPER, DUCK_LANG_ASSEMBLY,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "DABI64 call-frame contracts and native Reaper system-ABI adapters exist; their presence is not proof of a complete privileged syscall table.",
        "Require audited entry stubs, caller/argument validation, capability enforcement, copy-in/copy-out and booted-kernel conformance tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_DEVICE_BUSES, "USB, PCIe and NVMe",
        DUCK_LANG_C11 | DUCK_LANG_RUST, DUCK_LANG_REAPER,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Input/HID protocol logic and device discovery contracts exist; they are not xHCI, PCIe enumeration or NVMe storage drivers.",
        "For each controller, require real enumeration, BAR/resource validation, IOMMU/DMA handling, interrupts, reset and hardware/QEMU device tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_GPU_DRIVERS, "GPU drivers and graphics HAL",
        DUCK_LANG_C | DUCK_LANG_RUST, DUCK_LANG_ASSEMBLY,
        DUCK_LAYER_HOST_TESTED,
        "A host-testable GPU runtime and staged fault-recovery policy are present; backend callbacks are supplied by a trusted adapter.",
        "Do not claim an accelerated GPU driver until a vendor/backend adapter passes device, queue, memory, reset, display and physical-hardware qualification."
    ),
    DESCRIPTOR(
        DUCK_LAYER_FILESYSTEMS, "Filesystems",
        DUCK_LANG_REAPER, DUCK_LANG_C11,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper owns path/volume policy and the bounded RAM-VFS contracts; the documented persistent block/filesystem adapter is not attached.",
        "Require a real block backend, on-disk format implementation, journaling/recovery policy, crash tests and data-integrity tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_NETWORK_STACK, "Network stack",
        DUCK_LANG_REAPER | DUCK_LANG_RUST, DUCK_LANG_C11,
        DUCK_LAYER_HOST_TESTED,
        "The C11 kernel path contains IPv4/UDP/firewall policy and Reaper validates endpoint/capability requests; a NIC datapath is a separate gate.",
        "Require PCI/NIC discovery, a qualified driver, packet RX/TX, checksum/offload handling, queue ownership and loopback plus physical NIC tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_PROCESSES_SERVICES, "Processes and services",
        DUCK_LANG_REAPER | DUCK_LANG_RUST, DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper system programs describe process/service policy and the repository contains native service contracts.",
        "Require executable loading, process isolation, IPC dispatch, service supervision, crash containment and booted-session lifecycle tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_COMPOSITOR_WM, "Compositor and window manager",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Native desktop shell/compositor build targets and Wayland/wlroots build workflows exist as host-side components.",
        "Require a booted Duck session, input/output hotplug, GPU/software fallback, focus, multi-window and recovery tests on target hardware."
    ),
    DESCRIPTOR(
        DUCK_LAYER_MORA_DESKTOP, "Mora desktop",
        DUCK_LANG_CPP, DUCK_LANG_REAPER,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Mora desktop surfaces and shared presentation contracts exist; the native kernel bootstrap explicitly reports missing live compositor/input providers.",
        "A desktop preview is not a native session; require session-manager, compositor, input, services and recovery integration before release claims."
    ),
    DESCRIPTOR(
        DUCK_LAYER_SYSTEM_UTILITIES, "System utilities",
        DUCK_LANG_PYTYLIKI, DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "Pytyliki provides host inspection, bounded measurements and Embedded C workflows; Reaper can express selected system policies.",
        "A host diagnostic is not a privileged Duck utility; each native utility needs a DABI64/IPC contract, permissions and in-system tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_BUILD_TEST, "Build and test orchestration",
        DUCK_LANG_PYTYLIKI, DUCK_LANG_PYTHON,
        DUCK_LAYER_BUILD_INTEGRATED,
        "The repository already uses CMake, native Make/Meson targets, Python tooling and CI workflows for separate build/test domains.",
        "Pin compilers and dependencies per target; run host tests, freestanding builds, emulator boots and hardware qualification as distinct evidence."
    ),
    DESCRIPTOR(
        DUCK_LAYER_GAME_RUNTIME, "Game runtime",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_HOST_TESTED,
        "The DAK host game-engine core and deterministic contract tests exist; this does not imply a kernel graphics driver or a full native game runtime.",
        "Require Mora window/input integration, graphics backend qualification, audio contracts, controller support and game lifecycle tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_AI_INFRASTRUCTURE, "AI infrastructure",
        DUCK_LANG_CPP | DUCK_LANG_RUST, DUCK_LANG_PYTHON,
        DUCK_LAYER_SPECIFIED,
        "AI is scoped as a bounded user-space workload and integration boundary, not as an implicit kernel privilege or always-on service.",
        "Require model/runtime provenance, sandboxing, capability-scoped I/O, GPU/CPU budgets, cancellation, offline behavior and adversarial tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_GPU_ABSTRACTION, "GPU abstraction layer",
        DUCK_LANG_C11, DUCK_LANG_CPP | DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "The requested language role is recorded separately from the host-testable GPU runtime; no physical vendor implementation is inferred.",
        "Require a versioned C ABI, validated resource ownership, a software fallback, device-loss recovery and target-adapter tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_DISPLAY_MANAGER, "Display Manager",
        DUCK_LANG_RUST, DUCK_LANG_C11,
        DUCK_LAYER_SPECIFIED,
        "This entry defines the desired display-service language boundary, not a kernel modesetting or physical display driver.",
        "Require a real display backend, mode enumeration, hotplug, multi-monitor behavior and QEMU plus target-device tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_GRAPHICS_RENDERER, "Graphics Renderer",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ZIG,
        DUCK_LAYER_SPECIFIED,
        "The renderer language assignment is a target contract; it does not imply that C++, Rust or Zig backends are currently integrated into the booted Duck session.",
        "Pin each admitted toolchain, define one renderer ABI and compare output against deterministic software reference fixtures."
    ),
    DESCRIPTOR(
        DUCK_LAYER_RENDERER_2D, "2D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "This row separates 2D drawing primitives from the desktop shell and from GPU-driver ownership.",
        "Require deterministic path, clipping, rasterization, text and image tests with a software fallback and bounded allocations."
    ),
    DESCRIPTOR(
        DUCK_LAYER_RENDERER_3D, "3D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "This row records the intended 3D engine languages without asserting a qualified GPU or shader pipeline.",
        "Require validated buffers, shader and pipeline layouts, resource lifetime tests, device-loss handling and target GPU qualification."
    ),
    DESCRIPTOR(
        DUCK_LAYER_COMPOSITOR, "Compositor",
        DUCK_LANG_RUST, DUCK_LANG_CPP | DUCK_LANG_C11,
        DUCK_LAYER_SPECIFIED,
        "Compositing is a user-space session service; a host desktop or browser preview is not the Duck kernel compositor.",
        "Require real frame submission, surface ownership, damage tracking, synchronization, input focus, fallback rendering and booted-session tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_WINDOW_MANAGER, "Window Manager",
        DUCK_LANG_RUST, DUCK_LANG_REAPER | DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "The desired language boundary is recorded; window/session policy and the actual native window provider remain distinct integration concerns.",
        "Require native window handles, focus and stacking invariants, capability-checked actions, hotplug behavior and lifecycle recovery tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_MORA_SHELL, "Desktop Shell Mora",
        DUCK_LANG_REAPER, DUCK_LANG_CPP | DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_SPECIFIED,
        "Mora owns the Duck desktop experience; host/native previews do not prove a booted Duck session or authorize privileged operations.",
        "Require the live session manager, compositor, input providers and versioned service APIs; expose only capabilities reported as available."
    ),
    DESCRIPTOR(
        DUCK_LAYER_DESKTOP_WIDGETS, "Desktop Widgets",
        DUCK_LANG_CPP, DUCK_LANG_REAPER | DUCK_LANG_QML,
        DUCK_LAYER_SPECIFIED,
        "Widget language roles do not imply that every toolkit/runtime is shipped or available in the freestanding kernel.",
        "Require a bounded widget host, accessibility semantics, theme consistency, lifecycle cleanup and native Mora integration tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_ANIMATION_ENGINE, "Animation Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_DART,
        DUCK_LAYER_SPECIFIED,
        "The animation engine is a user-space presentation component, not a timing or scheduling mechanism in the kernel.",
        "Require bounded timelines, cancellation, reduced-motion support, frame-budget tests and deterministic fallback behavior."
    ),
    DESCRIPTOR(
        DUCK_LAYER_THEME_ENGINE, "Theme Engine",
        DUCK_LANG_REAPER, DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_SPECIFIED,
        "Theme policy and token composition are separate from renderer implementation; browser styling alone is not native system theming.",
        "Require a versioned token schema, validated contrast, safe fallback themes, live change rollback and native-client conformance."
    ),
    DESCRIPTOR(
        DUCK_LAYER_FONT_ENGINE, "Font Engine",
        DUCK_LANG_C, DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "This entry describes the intended font parsing and rasterization boundary without claiming full shaping or font format coverage.",
        "Require bounds-safe font parsing, glyph shaping/raster tests, hostile-font fuzzing, memory quotas and licensing/provenance checks."
    ),
    DESCRIPTOR(
        DUCK_LAYER_INPUT_MANAGER, "Input Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "Input contracts and HID protocol code do not by themselves establish a complete physical keyboard, pointer or controller path.",
        "Require a concrete input backend, interrupt and event delivery, hotplug, queue overflow handling and device-specific tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_TOUCHSCREEN_MANAGER, "Touchscreen Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "The desired input language assignment does not establish support for any touchscreen controller or digitizer protocol.",
        "Require per-device protocol drivers, calibrated coordinates, multitouch tracking, suspend/resume and physical-device tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_ACCESSIBILITY_ENGINE, "Accessibility Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "Accessibility is a user-space semantic and interaction service; visual compliance alone is not an exposed accessibility tree.",
        "Require a versioned accessibility tree, focus navigation, assistive-technology bridge tests, localization and screen-reader evaluation."
    ),
    DESCRIPTOR(
        DUCK_LAYER_NOTIFICATION_CENTER, "Notification Center",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "This entry records the policy and presentation ownership boundary; it does not establish a running boot-session notification service.",
        "Require authenticated IPC, sender identity, bounded queues, user preferences, persistence semantics and session lifecycle tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_SETTINGS_CENTER, "Settings Center",
        DUCK_LANG_REAPER, DUCK_LANG_CSHARP | DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "Reaper remains the canonical settings policy language; C# is limited to an explicitly versioned host adapter and is not a kernel language.",
        "Require typed schemas, atomic validated writes, rollback, capability checks and tests proving that adapters do not duplicate policy."
    ),
    DESCRIPTOR(
        DUCK_LAYER_FILE_MANAGER, "File Manager",
        DUCK_LANG_CPP, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "A desktop file-manager surface does not establish a complete persistent filesystem, mount service or permission-enforced VFS.",
        "Require integration with the canonical VFS/service API, safe path handling, atomic operations, permissions and recovery tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_SYSTEM_MONITOR, "System Monitor",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_SPECIFIED,
        "Host monitoring and kernel telemetry are separate; a dashboard does not imply privileged process-control authority.",
        "Require stable metrics contracts, bounded sampling, counter-width handling, access controls and target-side telemetry tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_APPLICATION_LAUNCHER, "Application Launcher",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "The launcher is a user-space policy/service boundary; catalogue presence alone does not make an application executable or trusted.",
        "Require manifest and signature validation, capability grants, bounded process launch, crash reporting and session tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_APP_SDK, "App SDK",
        DUCK_LANG_REAPER, DUCK_LANG_C | DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "The SDK is a versioned developer boundary and must not expose raw kernel authority to untrusted applications.",
        "Require fixed-width ABI definitions, ownership rules, compatibility fixtures, sample applications and independent SDK conformance tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_GUI_SCRIPTING, "GUI scripting",
        DUCK_LANG_LUA, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "Lua is scoped to an explicitly hosted user-space scripting runtime; it is not a kernel scripting or implicit shell-execution facility.",
        "Require an embedded runtime profile, capability-limited API, instruction and memory quotas, cancellation and adversarial script tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_UI_AUTOMATION, "UI automation",
        DUCK_LANG_PYTHON, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "Python automation is host/test tooling by default and does not execute inside the freestanding Duck kernel.",
        "Require explicit opt-in, a narrow authenticated automation API, action allowlists, audit records and host/session isolation tests."
    ),
    DESCRIPTOR(
        DUCK_LAYER_VISUAL_EFFECTS, "Visual Effects",
        DUCK_LANG_CPP, DUCK_LANG_GLSL | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "Effects and shaders are user-space graphics inputs; a GLSL source file is not a GPU driver or proof of shader execution.",
        "Require shader compilation and reflection, validated resource bounds, CPU fallback, GPU reset tests and target-specific visual fixtures."
    ),
    DESCRIPTOR(
        DUCK_LAYER_DESKTOP_3D, "3D Desktop",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "A spatial desktop is an optional user-space presentation mode and is not enabled by cataloguing its language roles.",
        "Require compositor and input integration, frame/memory budgets, accessibility and reduced-motion behavior, device-loss fallback and target tests."
    )
};

/*
 * The desktop/graphics catalogue is separate to preserve the original
 * 19-entry OS-layer API and IDs. No entry is marked hardware-qualified.
 */
static const DuckLayerDescriptorV1 duck_desktop_layers[DUCK_LANGUAGE_STACK_DESKTOP_COUNT] = {
    DESCRIPTOR(
        DUCK_DESKTOP_GPU_ABSTRACTION, "GPU abstraction layer",
        DUCK_LANG_C11, DUCK_LANG_CPP | DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "A versioned C11 GPU runtime ABI, bounded resource model and callback-backed host tests exist; this is not a vendor GPU driver.",
        "Require a concrete backend, real device discovery, queue/resource submission, fences, recovery and per-device qualification."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_DISPLAY_MANAGER, "Display Manager",
        DUCK_LANG_RUST, DUCK_LANG_C11,
        DUCK_LAYER_SPECIFIED,
        "Display policy and a CPU framebuffer presentation core exist; a Rust display-manager backend is not qualified.",
        "Require connector/mode discovery, atomic state changes, hotplug, framebuffer ownership, rollback and display-device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_GRAPHICS_RENDERER, "Graphics Renderer",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ZIG,
        DUCK_LAYER_HOST_TESTED,
        "Host-native UI layout/rendering and GPU API contracts exist; these do not establish a complete accelerated renderer.",
        "Require a real renderer backend, shader/pipeline lifecycle, fallback, GPU synchronization and visual regression."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_RENDER_2D, "2D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_HOST_TESTED,
        "CPU composition and host-side layout primitives exist; a complete native 2D acceleration path is not established.",
        "Require clipping, transforms, text/glyph integration, damage tracking, color management and renderer conformance tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_RENDER_3D, "3D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "Render-graph and GPU resource contracts describe the target; no qualified native 3D driver path exists.",
        "Require shader compiler/backend integration, device queues, synchronization, memory residency and GPU hardware tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_COMPOSITOR, "Compositor",
        DUCK_LANG_RUST, DUCK_LANG_CPP | DUCK_LANG_C11,
        DUCK_LAYER_HOST_TESTED,
        "A deterministic CPU framebuffer compositor is host-testable; kernel surface ownership and GPU acceleration remain separate.",
        "Require process-owned surfaces, capability-checked imports, input routing, vblank pacing, display recovery and booted-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_WINDOW_MANAGER, "Window Manager",
        DUCK_LANG_RUST, DUCK_LANG_REAPER | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper window policy and a host-native C++ desktop window implementation exist; the target Rust backend is not qualified.",
        "Require a kernel-owned session, focus/input arbitration, lifetime isolation, multi-monitor layout and recovery tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_MORA_SHELL, "Desktop Shell Mora",
        DUCK_LANG_REAPER, DUCK_LANG_CPP | DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Mora policy, web shell and host-native panels exist; JavaScript assets do not prove TypeScript runtime or native Duck session support.",
        "Require a stable Reaper-to-shell ABI, native session bootstrap, capability broker and booted desktop integration tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_WIDGETS, "Desktop Widgets",
        DUCK_LANG_CPP, DUCK_LANG_REAPER | DUCK_LANG_QML,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Qt/C++ panels and QML UI Foundry surfaces exist in host desktop tooling; they are not kernel widgets.",
        "Require accessibility, DPI scaling, lifecycle, theme synchronization and native-session rendering tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_ANIMATION_ENGINE, "Animation Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_DART,
        DUCK_LAYER_SPECIFIED,
        "Mora CSS/JavaScript motion and game animation interfaces exist; a general C++/Rust/Dart animation runtime is not qualified.",
        "Require deterministic clocks, reduced-motion policy, frame pacing, interruption semantics and visual timing tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_THEME_ENGINE, "Theme Engine",
        DUCK_LANG_REAPER, DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper theme policy and Mora CSS/JSON tokens exist; TypeScript support is not inferred from JavaScript.",
        "Require a versioned token schema, contrast validation, atomic theme switching and cross-surface visual tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_FONT_ENGINE, "Font Engine",
        DUCK_LANG_C, DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "Typography and design tokens exist, but a standalone font shaping/rasterization engine has not been qualified.",
        "Require font parsing, shaping, fallback, glyph rasterization, bounded caches, fuzzing and multilingual rendering tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_INPUT_MANAGER, "Input Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_HOST_TESTED,
        "Bounded event queues and HID/Bluetooth protocol helpers are host-tested; physical enumeration and transfer delivery are not qualified.",
        "Require real USB/Bluetooth backends, focus-safe routing, hotplug, remapping and physical input-device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_TOUCHSCREEN_MANAGER, "Touchscreen Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Touch event contracts and bounded input decoders exist; no physical touchscreen controller is qualified.",
        "Require controller drivers, calibration, multitouch tracking, palm rejection, gesture arbitration and device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_ACCESSIBILITY_ENGINE, "Accessibility Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper accessibility policy and host-side hooks exist; a system-wide native accessibility service is not complete.",
        "Require an accessible object tree, assistive-technology bridge, keyboard navigation, screen-reader tests and app conformance."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_NOTIFICATION_CENTER, "Notification Center",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper notification policy and Mora host panels exist; kernel-backed event transport and supervised lifecycle remain separate.",
        "Require generation-bound IPC, permission policy, expiry semantics, focus behavior and booted-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_SETTINGS_CENTER, "Settings Center",
        DUCK_LANG_REAPER, DUCK_LANG_CSHARP | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper settings policy and C++ host panels exist; C# remains limited to its approved host interop scope.",
        "Require typed schemas, capability-gated writes, transactional persistence, rollback, migration and session-integration tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_FILE_MANAGER, "File Manager",
        DUCK_LANG_CPP, DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "Host file workbench and Reaper VFS policy exist; complete process-safe kernel filesystem access is not established.",
        "Require kernel VFS/block integration, mount lifecycle, permissions, atomic operations and crash-consistency tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_SYSTEM_MONITOR, "System Monitor",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Native processor-control and performance-policy components exist; a complete live Rust monitor service is not qualified.",
        "Require stable kernel telemetry, per-process accounting, bounded sampling, permission filtering and live-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_APPLICATION_LAUNCHER, "Application Launcher",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Mora app catalogue and host launch surfaces exist; the booted kernel process loader and syscall path remain incomplete.",
        "Require authenticated manifests, package verification, capability policy, launch/exit reporting and recovery tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_APP_SDK, "App SDK",
        DUCK_LANG_REAPER, DUCK_LANG_C | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "DABI64 headers and Reaper host adapters exist; complete booted-process syscall enforcement is not established.",
        "Require ABI/version negotiation, safe user-copy, handle generations, compatibility fixtures and real user-process tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_GUI_SCRIPTING, "GUI scripting",
        DUCK_LANG_LUA, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "A Lua runtime/adapter is not registered in the verified DAK integration graph; Reaper UI policy is separate.",
        "Require a pinned Lua runtime, capability-scoped bindings, instruction/memory quotas, signing policy and sandbox tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_UI_AUTOMATION, "UI automation",
        DUCK_LANG_PYTHON, DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "Python test/validation tooling exists; system-wide desktop automation needs a dedicated host adapter and permission boundary.",
        "Require explicit grants, element identity, bounded actions, audit trail, cancellation and running-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_VISUAL_EFFECTS, "Visual Effects",
        DUCK_LANG_CPP, DUCK_LANG_GLSL | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "GPU effect/shader contracts exist; shader compilation, effects runtime and Odin adapter are not qualified.",
        "Require a trusted shader compiler, sandboxed pipeline creation, resource limits, device-loss handling and per-GPU tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_3D_DESKTOP, "3D Desktop",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "A spatial Mora prototype and GPU API contract exist; accelerated native 3D desktop is not a booted Duck feature.",
        "Require native compositor integration, qualified 3D backend, input/focus semantics, accessibility, frame pacing and hardware tests."
    )
};

/*
 * The desktop/graphics catalogue is separate to preserve the original
 * 19-entry OS-layer API and IDs. No entry is marked hardware-qualified.
 */
static const DuckLayerDescriptorV1 duck_desktop_layers[DUCK_LANGUAGE_STACK_DESKTOP_COUNT] = {
    DESCRIPTOR(
        DUCK_DESKTOP_GPU_ABSTRACTION, "GPU abstraction layer",
        DUCK_LANG_C11, DUCK_LANG_CPP | DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "A versioned C11 GPU runtime ABI, bounded resource model and callback-backed host tests exist; this is not a vendor GPU driver.",
        "Require a concrete backend, real device discovery, queue/resource submission, fences, recovery and per-device qualification."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_DISPLAY_MANAGER, "Display Manager",
        DUCK_LANG_RUST, DUCK_LANG_C11,
        DUCK_LAYER_SPECIFIED,
        "Display policy and a CPU framebuffer presentation core exist; a Rust display-manager backend is not qualified.",
        "Require connector/mode discovery, atomic state changes, hotplug, framebuffer ownership, rollback and display-device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_GRAPHICS_RENDERER, "Graphics Renderer",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ZIG,
        DUCK_LAYER_HOST_TESTED,
        "Host-native UI layout/rendering and GPU API contracts exist; these do not establish a complete accelerated renderer.",
        "Require a real renderer backend, shader/pipeline lifecycle, fallback, GPU synchronization and visual regression."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_RENDER_2D, "2D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_HOST_TESTED,
        "CPU composition and host-side layout primitives exist; a complete native 2D acceleration path is not established.",
        "Require clipping, transforms, text/glyph integration, damage tracking, color management and renderer conformance tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_RENDER_3D, "3D Rendering Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "Render-graph and GPU resource contracts describe the target; no qualified native 3D driver path exists.",
        "Require shader compiler/backend integration, device queues, synchronization, memory residency and GPU hardware tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_COMPOSITOR, "Compositor",
        DUCK_LANG_RUST, DUCK_LANG_CPP | DUCK_LANG_C11,
        DUCK_LAYER_HOST_TESTED,
        "A deterministic CPU framebuffer compositor is host-testable; kernel surface ownership and GPU acceleration remain separate.",
        "Require process-owned surfaces, capability-checked imports, input routing, vblank pacing, display recovery and booted-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_WINDOW_MANAGER, "Window Manager",
        DUCK_LANG_RUST, DUCK_LANG_REAPER | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper window policy and a host-native C++ desktop window implementation exist; the target Rust backend is not qualified.",
        "Require a kernel-owned session, focus/input arbitration, lifetime isolation, multi-monitor layout and recovery tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_MORA_SHELL, "Desktop Shell Mora",
        DUCK_LANG_REAPER, DUCK_LANG_CPP | DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Mora policy, web shell and host-native panels exist; JavaScript assets do not prove TypeScript runtime or native Duck session support.",
        "Require a stable Reaper-to-shell ABI, native session bootstrap, capability broker and booted desktop integration tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_WIDGETS, "Desktop Widgets",
        DUCK_LANG_CPP, DUCK_LANG_REAPER | DUCK_LANG_QML,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Qt/C++ panels and QML UI Foundry surfaces exist in host desktop tooling; they are not kernel widgets.",
        "Require accessibility, DPI scaling, lifecycle, theme synchronization and native-session rendering tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_ANIMATION_ENGINE, "Animation Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_DART,
        DUCK_LAYER_SPECIFIED,
        "Mora CSS/JavaScript motion and game animation interfaces exist; a general C++/Rust/Dart animation runtime is not qualified.",
        "Require deterministic clocks, reduced-motion policy, frame pacing, interruption semantics and visual timing tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_THEME_ENGINE, "Theme Engine",
        DUCK_LANG_REAPER, DUCK_LANG_TYPESCRIPT,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper theme policy and Mora CSS/JSON tokens exist; TypeScript support is not inferred from JavaScript.",
        "Require a versioned token schema, contrast validation, atomic theme switching and cross-surface visual tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_FONT_ENGINE, "Font Engine",
        DUCK_LANG_C, DUCK_LANG_CPP,
        DUCK_LAYER_SPECIFIED,
        "Typography and design tokens exist, but a standalone font shaping/rasterization engine has not been qualified.",
        "Require font parsing, shaping, fallback, glyph rasterization, bounded caches, fuzzing and multilingual rendering tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_INPUT_MANAGER, "Input Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_HOST_TESTED,
        "Bounded event queues and HID/Bluetooth protocol helpers are host-tested; physical enumeration and transfer delivery are not qualified.",
        "Require real USB/Bluetooth backends, focus-safe routing, hotplug, remapping and physical input-device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_TOUCHSCREEN_MANAGER, "Touchscreen Manager",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Touch event contracts and bounded input decoders exist; no physical touchscreen controller is qualified.",
        "Require controller drivers, calibration, multitouch tracking, palm rejection, gesture arbitration and device tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_ACCESSIBILITY_ENGINE, "Accessibility Engine",
        DUCK_LANG_CPP, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper accessibility policy and host-side hooks exist; a system-wide native accessibility service is not complete.",
        "Require an accessible object tree, assistive-technology bridge, keyboard navigation, screen-reader tests and app conformance."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_NOTIFICATION_CENTER, "Notification Center",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper notification policy and Mora host panels exist; kernel-backed event transport and supervised lifecycle remain separate.",
        "Require generation-bound IPC, permission policy, expiry semantics, focus behavior and booted-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_SETTINGS_CENTER, "Settings Center",
        DUCK_LANG_REAPER, DUCK_LANG_CSHARP | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Reaper settings policy and C++ host panels exist; C# remains limited to its approved host interop scope.",
        "Require typed schemas, capability-gated writes, transactional persistence, rollback, migration and session-integration tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_FILE_MANAGER, "File Manager",
        DUCK_LANG_CPP, DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "Host file workbench and Reaper VFS policy exist; complete process-safe kernel filesystem access is not established.",
        "Require kernel VFS/block integration, mount lifecycle, permissions, atomic operations and crash-consistency tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_SYSTEM_MONITOR, "System Monitor",
        DUCK_LANG_C11, DUCK_LANG_RUST,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "Native processor-control and performance-policy components exist; a complete live Rust monitor service is not qualified.",
        "Require stable kernel telemetry, per-process accounting, bounded sampling, permission filtering and live-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_APPLICATION_LAUNCHER, "Application Launcher",
        DUCK_LANG_REAPER, DUCK_LANG_CPP,
        DUCK_LAYER_BUILD_INTEGRATED,
        "Mora app catalogue and host launch surfaces exist; the booted kernel process loader and syscall path remain incomplete.",
        "Require authenticated manifests, package verification, capability policy, launch/exit reporting and recovery tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_APP_SDK, "App SDK",
        DUCK_LANG_REAPER, DUCK_LANG_C | DUCK_LANG_CPP,
        DUCK_LAYER_POLICY_IMPLEMENTED,
        "DABI64 headers and Reaper host adapters exist; complete booted-process syscall enforcement is not established.",
        "Require ABI/version negotiation, safe user-copy, handle generations, compatibility fixtures and real user-process tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_GUI_SCRIPTING, "GUI scripting",
        DUCK_LANG_LUA, DUCK_LANG_REAPER,
        DUCK_LAYER_SPECIFIED,
        "A Lua runtime/adapter is not registered in the verified DAK integration graph; Reaper UI policy is separate.",
        "Require a pinned Lua runtime, capability-scoped bindings, instruction/memory quotas, signing policy and sandbox tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_UI_AUTOMATION, "UI automation",
        DUCK_LANG_PYTHON, DUCK_LANG_REAPER,
        DUCK_LAYER_HOST_TESTED,
        "Python test/validation tooling exists; system-wide desktop automation needs a dedicated host adapter and permission boundary.",
        "Require explicit grants, element identity, bounded actions, audit trail, cancellation and running-session tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_VISUAL_EFFECTS, "Visual Effects",
        DUCK_LANG_CPP, DUCK_LANG_GLSL | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "GPU effect/shader contracts exist; shader compilation, effects runtime and Odin adapter are not qualified.",
        "Require a trusted shader compiler, sandboxed pipeline creation, resource limits, device-loss handling and per-GPU tests."
    ),
    DESCRIPTOR(
        DUCK_DESKTOP_3D_DESKTOP, "3D Desktop",
        DUCK_LANG_CPP, DUCK_LANG_RUST | DUCK_LANG_ODIN,
        DUCK_LAYER_SPECIFIED,
        "A spatial Mora prototype and GPU API contract exist; accelerated native 3D desktop is not a booted Duck feature.",
        "Require native compositor integration, qualified 3D backend, input/focus semantics, accessibility, frame pacing and hardware tests."
    )
};

static bool text_present(const char *value)
{
    return value != NULL && value[0] != '\0';
}

size_t duck_language_stack_count(void)
{
    return DUCK_LANGUAGE_STACK_LAYER_COUNT;
}

const DuckLayerDescriptorV1 *duck_language_stack_at(size_t index)
{
    if (index >= DUCK_LANGUAGE_STACK_LAYER_COUNT) {
        return NULL;
    }
    return &duck_layers[index];
}

const DuckLayerDescriptorV1 *duck_language_stack_find(uint32_t layer_id)
{
    size_t index;
    for (index = 0U; index < DUCK_LANGUAGE_STACK_LAYER_COUNT; ++index) {
        if (duck_layers[index].layer_id == layer_id) {
            return &duck_layers[index];
        }
    }
    return NULL;
}

bool duck_language_stack_validate(
    const DuckLayerDescriptorV1 *layers,
    size_t layer_count
)
{
    size_t index;

    if (layers == NULL || layer_count == 0U ||
        layer_count > DUCK_LANGUAGE_STACK_MAX_LAYERS) {
        return false;
    }

    for (index = 0U; index < layer_count; ++index) {
        const DuckLayerDescriptorV1 *layer = &layers[index];
        size_t prior;

        if (layer->abi_version != DUCK_LANGUAGE_STACK_ABI_VERSION ||
            layer->struct_size != (uint32_t)sizeof(DuckLayerDescriptorV1) ||
            layer->layer_id == 0U ||
            layer->layer_id > DUCK_DESKTOP_3D_DESKTOP ||
            layer->primary_languages == 0U ||
            ((layer->primary_languages | layer->additional_languages) &
             ~DUCK_LANG_ALL_MASK) != 0U ||
            (layer->primary_languages & layer->additional_languages) != 0U ||
            layer->maturity < DUCK_LAYER_SPECIFIED ||
            layer->maturity > DUCK_LAYER_RELEASE_VERIFIED ||
            !text_present(layer->name) ||
            !text_present(layer->evidence) ||
            !text_present(layer->qualification_gate)) {
            return false;
        }

        for (prior = 0U; prior < index; ++prior) {
            if (layers[prior].layer_id == layer->layer_id) {
                return false;
            }
        }
    }

    return true;
}

bool duck_language_stack_validate_current(void)
{
    size_t index;

    if (!duck_language_stack_validate(
            duck_layers, DUCK_LANGUAGE_STACK_LAYER_COUNT)) {
        return false;
    }

    for (index = 0U; index < DUCK_LANGUAGE_STACK_LAYER_COUNT; ++index) {
        if (duck_layers[index].layer_id != (uint32_t)(index + 1U)) {
            return false;
        }
    }

    return true;
}


size_t duck_desktop_stack_count(void)
{
    return DUCK_LANGUAGE_STACK_DESKTOP_COUNT;
}

const DuckLayerDescriptorV1 *duck_desktop_stack_at(size_t index)
{
    if (index >= DUCK_LANGUAGE_STACK_DESKTOP_COUNT) {
        return NULL;
    }
    return &duck_desktop_layers[index];
}

const DuckLayerDescriptorV1 *duck_desktop_stack_find(uint32_t subsystem_id)
{
    size_t index;
    for (index = 0U; index < DUCK_LANGUAGE_STACK_DESKTOP_COUNT; ++index) {
        if (duck_desktop_layers[index].layer_id == subsystem_id) {
            return &duck_desktop_layers[index];
        }
    }
    return NULL;
}

bool duck_desktop_stack_validate_current(void)
{
    size_t index;
    if (!duck_language_stack_validate(
            duck_desktop_layers, DUCK_LANGUAGE_STACK_DESKTOP_COUNT)) {
        return false;
    }
    for (index = 0U; index < DUCK_LANGUAGE_STACK_DESKTOP_COUNT; ++index) {
        if (duck_desktop_layers[index].layer_id !=
            ((uint32_t)DUCK_DESKTOP_GPU_ABSTRACTION + (uint32_t)index)) {
            return false;
        }
    }
    return true;
}

bool duck_language_stack_validate_all(void)
{
    return duck_language_stack_validate_current() &&
           duck_desktop_stack_validate_current() &&
           DUCK_LANGUAGE_STACK_TOTAL_COUNT == 44U;
}

const char *duck_language_name(uint32_t language_mask)
{
    switch (language_mask) {
        case DUCK_LANG_ASSEMBLY: return "Assembly";
        case DUCK_LANG_C: return "C";
        case DUCK_LANG_C11: return "C11";
        case DUCK_LANG_REAPER: return "Reaper";
        case DUCK_LANG_RUST: return "Rust";
        case DUCK_LANG_CPP: return "C++";
        case DUCK_LANG_PYTYLIKI: return "Pytyliki";
        case DUCK_LANG_PYTHON: return "Python";
        case DUCK_LANG_TYPESCRIPT: return "TypeScript";
        case DUCK_LANG_QML: return "QML";
        case DUCK_LANG_CSHARP: return "C#";
        case DUCK_LANG_ZIG: return "Zig";
        case DUCK_LANG_ODIN: return "Odin";
        case DUCK_LANG_DART: return "Dart";
        case DUCK_LANG_LUA: return "Lua";
        case DUCK_LANG_GLSL: return "GLSL";
        default: return "unknown";
    }
}

const char *duck_layer_maturity_name(uint32_t maturity)
{
    switch (maturity) {
        case DUCK_LAYER_SPECIFIED: return "specified";
        case DUCK_LAYER_POLICY_IMPLEMENTED: return "policy-implemented";
        case DUCK_LAYER_HOST_TESTED: return "host-tested";
        case DUCK_LAYER_BUILD_INTEGRATED: return "build-integrated";
        case DUCK_LAYER_HARDWARE_QUALIFIED: return "hardware-qualified";
        case DUCK_LAYER_RELEASE_VERIFIED: return "release-verified";
        default: return "unknown";
    }
}

bool duck_layer_is_hardware_qualified(const DuckLayerDescriptorV1 *layer)
{
    return layer != NULL &&
        layer->abi_version == DUCK_LANGUAGE_STACK_ABI_VERSION &&
        layer->struct_size == (uint32_t)sizeof(DuckLayerDescriptorV1) &&
        (layer->maturity == DUCK_LAYER_HARDWARE_QUALIFIED ||
         layer->maturity == DUCK_LAYER_RELEASE_VERIFIED);
}
