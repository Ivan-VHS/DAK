# DAK Anthem — Mobile Operating System v1

**Product identity:** DAK Anthem is a full-fledged mobile operating system in the DAK family. It is designed for smartphones, tablets, foldable devices, rugged handhelds and other mobile computing form factors. It is not a music player, media app or desktop-only launcher.

**Status:** product architecture and implementation baseline. This document defines the intended system; it does not claim that every device or subsystem is already implemented, bootable or hardware-qualified.

## 1. Product doctrine

DAK Anthem owns the complete mobile-device experience: boot, kernel and platform adaptation, device discovery, touch-first system shell, applications, security, connectivity, power management, updates, recovery and accessibility. The product goal is a coherent, polished and dependable mobile OS that scales across device classes without fragmenting its identity.

"Any mobile device" is a compatibility objective, not a promise that one binary will run on every board. Every supported model needs a verified device profile, appropriate boot chain, drivers, power/thermal policy, display/input calibration and a repeatable qualification record.

## 2. Device classes and scaling

The design must support, through explicit profiles:

- Smartphones: compact touch layouts, telephony, SIM/eSIM, cellular data, one-handed reachability and background-work limits.
- Tablets: adaptive multi-column layouts, stylus/keyboard support, split-screen and desktop-like productivity modes.
- Foldables: posture-aware transitions, inner/outer display profiles, continuity when folding and unfolding, and window reflow.
- Rugged and specialist handhelds: programmable hardware keys, barcode/scanner/camera accessories, glove-friendly touch and replaceable battery profiles where hardware permits.
- Mobile PCs and other portable devices: keyboard, pointer, external displays, docking and power-policy adaptation.

The UI must respond to viewport size, density, orientation, input capabilities, posture, safe areas and accessibility scale. A small-screen phone layout must not simply be stretched to tablet dimensions.

## 3. System architecture

1. **Boot and architecture layer** — firmware discovery, verified boot handoff, per-architecture startup, memory map validation and early diagnostics.
2. **Kernel and execution** — memory management, scheduling, processes, IPC, filesystem, permissions, timers, suspend/resume and fault recovery.
3. **Hardware abstraction and drivers** — display/GPU, touch, stylus, buttons, audio, cameras, sensors, storage, USB, Wi-Fi, Bluetooth, NFC, GNSS, cellular modem and power/thermal devices.
4. **System services** — device registry, settings, networking, telephony, notifications, location, media, package management, update orchestration and diagnostics.
5. **Anthem shell** — lock screen, home surface, app launcher, universal search, quick settings, notification shade, task switcher, multi-window, setup and recovery.
6. **Application platform** — signed packages, lifecycle, permissions, background execution, secure storage, notifications, deep links, accessibility and versioned system APIs.
7. **Trust and security** — verified boot, measured state where supported, process isolation, capability permissions, app sandboxing, encrypted user data, secure credential handling and auditable privileged operations.
8. **Power and resilience** — battery-aware scheduling, suspend/resume, thermal throttling policy, background budgets, crash recovery and atomic system updates with rollback.

## 4. Hardware and architecture strategy

Keep portable policy and service contracts separate from architecture-specific mechanisms. Do not reuse the x86_64 DABI64 execution ABI on ARM64 or another architecture without an explicit adapter and compatibility contract.

The target matrix is profile-driven:
- **ARM64:** primary mobile bring-up target.
- **x86_64:** mobile/tablet and convertible profiles where firmware and hardware qualify.
- **RISC-V and additional architectures:** experimental until boot, interrupt, MMU, timer, storage, display and input evidence is available.

A board profile must identify SoC, board revision, firmware/boot method, memory layout, display pipeline, touch controller, radio/modem stack, power controller, required drivers, known limits and qualification evidence. Unsupported hardware must fail clearly rather than silently exposing nonfunctional controls.

## 5. Core user experiences

| Surface | Responsibility |
|---|---|
| Home | At-a-glance device state, widgets, pinned apps and adaptive workspace |
| App launcher | Search, categories, app permissions and install state |
| Control Center | Network, radio, brightness, sound, privacy and power controls |
| Notifications | Grouped alerts, actions, quiet modes and per-app controls |
| Multitasking | Recent apps, split-screen, floating windows and foldable continuity |
| Settings | Device, display, input, privacy, security, network, battery and accessibility |
| Device setup | Hardware profile detection, account/privacy setup and migration |
| Updates & recovery | Signed update verification, staged installation, rollback and recovery mode |

All surfaces must define loading, empty, unavailable, permission-denied, offline, error, interrupted and recovery states. Live telemetry must come from real capability-checked device providers; never fill missing values with demo numbers.

## 6. Security and update invariants

- Only authenticated, integrity-checked system images may enter the install path.
- Privileged controls must call an explicit system service with capability checks and audit events.
- Applications receive least-privilege permissions with understandable, revocable user controls.
- Sensitive data is encrypted at rest when platform hardware and key services permit it.
- OTA updates are signed, versioned, resumable, atomic where possible and protected by rollback/recovery policy.
- Recovery must remain available when a normal system update or user-space service fails.

## 7. Relationship to the DAK family

- **DAK core:** shared system engineering, kernel research, native contracts, security model, integration and build evidence.
- **Mora:** DAK's desktop shell for desktop-class sessions; it is not the mobile shell.
- **DAK Anthem:** the dedicated mobile operating system and touch-first system experience.
- **Reaper:** language/tooling and versioned integration workflows; it does not replace the native kernel or hardware drivers.
- **Pytyliki:** optional hardware measurement and device qualification evidence.
- **OPlague:** host/device lifecycle and driver-boundary integration where the contract applies.

Shared concepts do not mean one binary, one kernel ABI or one UI layout for every device. Each platform has an explicit build target, ABI adapter, capability set and qualification record.

## 8. Implementation roadmap

- [ ] Establish the Anthem source tree, build targets, architecture matrix and device-profile schema.
- [ ] Bring up the first ARM64 reference board with serial diagnostics, timer, interrupt controller and memory validation.
- [ ] Add display, touch, storage, networking and power providers for the reference profile.
- [ ] Deliver a native touch-first shell with lock screen, home, launcher, Control Center and settings.
- [ ] Implement signed package installation, permission UI, app lifecycle and secure storage.
- [ ] Implement suspend/resume, battery and thermal policy, OTA update and recovery with rollback.
- [ ] Add automated device tests, accessibility checks, performance budgets and per-model qualification reports.
- [ ] Expand the certified profile matrix to tablets, foldables and additional mobile hardware.

## 9. Definition of done

A device is supported only when its named profile builds reproducibly, boots on the actual hardware, passes kernel and driver tests, renders and accepts input correctly, handles radios/storage/power safely, updates and recovers, and passes accessibility, security and stability checks. A concept screen, host test or successful compile alone is not device qualification.

**Naming invariant:** always call this product **DAK Anthem** and describe it as a mobile operating system. Never classify it as a music player or audio workstation.
