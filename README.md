<!-- DAK README · English · top-tier repository identity v1 -->
<!-- DAK / editorial README identity 2027 -->
<div align="center">
<h1>DAK — Operating System Ecosystem</h1>
<p><strong>A traceable systems foundation for DAK desktop and DAK Anthem mobile operating systems.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>

<img src="docs/readme-assets/identity-hero.svg" alt="DAK product identity banner" width="100%" />
</div>

## Overview

DAK is the canonical systems foundation and integration repository for the DAK product family. The currently documented desktop target is an experimental x86_64 operating system with the Mora desktop shell. **DAK Anthem is the dedicated mobile operating system in the DAK family**, designed for smartphones, tablets, foldables, rugged handhelds and other mobile computing devices. Anthem is a complete OS product—not a music player or media app. Broad device compatibility is the product goal; each device still requires a qualified hardware profile, boot path and driver set.

## Product family

- **DAK core / DAK OS:** shared kernel engineering, native contracts, services and system integration; the current documented boot target is experimental x86_64.
- **Mora:** desktop shell and desktop session centre for DAK OS.
- **DAK Anthem:** a separate, touch-first mobile operating system for phones, tablets, foldables and other mobile devices, with adaptive UI, device services, power management, security, app lifecycle, signed updates and recovery as core system domains.

The DAK Anthem architecture and roadmap are defined in [DAK Anthem Mobile OS v1](docs/DAK_ANTHEM_MOBILE_OS_V1.md). This product definition does not imply universal device support or a completed mobile release.

## System capabilities

- Experimental boot foundation with Limine handoff validation, machine-state setup, memory-map checks, early frame allocation, paging groundwork and serial/framebuffer diagnostics.
- Versioned DABI64 plus boot, driver, service, package and capability interfaces.
- Three kernel ownership domains: Platform Core, Execution & Trust Core, and Device & I/O Fabric.
- Staged user-space service startup, supervision, IPC, telemetry, recovery and update interfaces.
- Mora desktop shell built with Qt 6 / C++20, including an application catalogue, workspaces, status surfaces and dock.
- DAK Anthem mobile OS product architecture and existing semantic mobile UI surfaces for home, Control Center, device setup and updates; native hardware bring-up remains a separately qualified implementation task.
- Reaper `.rpr` application layer for system policy, package/image manifests, compatibility decisions and cross-repository workflows.

## Boot and service architecture

```text
DESKTOP TARGET (experimental x86_64):
BIOS / UEFI → Limine → DAK kernel → DABI64 → system services → Mora desktop shell.

MOBILE TARGET (profile-qualified per device):
Device firmware → architecture-specific boot / HAL → DAK Anthem kernel and mobile services → touch-first Anthem shell and apps.
```

## Quick start and verification

Host-side checks use npm, CMake 3.21+ and a C11-capable compiler. Freestanding kernel targets use the configured native toolchain, including Clang/LLD. Run the commands from the repository root.

```bash
npm test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -C native kernel initramfs test services-test
make -C native compat-test
```

## Implementation status

The native boot path is an experimental Stage 1 foundation. A successful host build or contract test is not proof of a complete bootable, desktop-capable operating system. Kernel, user-space and desktop maturity are tracked separately; use the implementation-status document for the current evidence.

## Architecture ownership

Kernel and platform adapters remain native. Reaper owns system policy and user-space orchestration through versioned DABI64 and native contracts. Mora is the desktop shell, not a substitute for a qualified kernel or service implementation.

## Documentation

- [Architecture](docs/ARCHITECTURE_2.md)
- [DAK Anthem mobile OS architecture](docs/DAK_ANTHEM_MOBILE_OS_V1.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Host and native checks

Host tests and native freestanding targets are separate verification lanes. Passing one lane does not certify the others; retain the relevant build and test output with each implementation claim.

## Contributing and license

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). DAK maturity claims are limited to documented and tested implementation slices.</sub>

## Visual identity and evidence

The cover is a typographic brand asset, not a screenshot of a running DAK build. Existing atlas and architecture artwork remains a concept or system map unless it is tied to a captured executable build. A genuine desktop capture must identify the boot image or build manifest, commit, machine profile, graphics backend and capture session. Kernel boot success, host tests and a desktop session are separate claims and must never be collapsed into one badge.

<details>
<summary>Expanded engineering field guide · 2027</summary>

## Extended engineering field guide

This appendix is a maintainer reference for **DAK**. It expands the project-specific contract above; it does not claim that a planned feature already exists. A capability is current only when its implementation, tests and documentation agree. Treat every statement as a claim that must be traceable to code, configuration, a reproducible command or a captured result.

### How to read status

Use precise language. **Implemented** means code exists on the default branch; **verified** means the named check passed on the stated revision and environment; **experimental** means behavior or compatibility is still bounded; **planned** means no implementation claim is made. A passing host test is not proof of a freestanding target, a graphical session or a production deployment. State the exact lane that was checked.

### Architecture and ownership

Give every responsibility one primary owner. Keep policy, orchestration, domain rules, native execution, adapters and presentation separate where their trust or lifecycle differs. Public boundaries need a version, an input contract, an output contract, an error model and a compatibility rule. Cross-module calls must not quietly bypass the documented owner. When a boundary changes, update its consumer contract and its verification at the same time.

### Inputs, data and state

Treat files, network responses, user input, manifests and external tool output as untrusted until parsed and validated. Validate type, encoding, size, depth, numeric range and path semantics before performing side effects. Give persistent formats explicit versions. State transitions must be named and reviewable; describe what happens on restart, interruption, duplicate requests, partial writes and concurrent access. Prefer atomic updates and bounded recovery over silent repair.

### Failure behavior

Errors are part of the product contract. Give stable diagnostics to failures that users or automation need to recognize. Preserve the original cause, identify the affected resource and tell the operator the safe next action. Do not convert an unknown error into success, do not swallow failed cleanup, and do not retry a non-idempotent operation without a request identity or equivalent guard. A cancelled task must stop producing side effects after cancellation is acknowledged.

### Security and privacy

Use least privilege. Separate inspection from mutation, preview from execution, and a validated plan from permission to perform it. Destructive or remote actions require an explicit authorization path. Bound archives, parsers, decompression, recursion, output volume, time and memory. Never commit tokens, private keys, personal data or unredacted local paths. Logging should be useful without copying secrets or private payloads into long-lived records. Document what stays local and what crosses a process or network boundary.

### Reproducibility and evidence

A reproducible result names the source revision, build configuration, toolchain, platform, relevant inputs, parameters and command. For randomized or simulation workflows, record the seed and the clock model. For benchmarks, record the host and avoid universal rankings from one run. For release artifacts, retain checksums, manifests and provenance. A screenshot is evidence only when it is captured from a named running build and can be tied to its revision and environment; a diagram or concept render must be labelled as such.

### Performance and resource discipline

Set explicit budgets for memory, CPU, I/O, latency, startup time and retained data. Every unbounded loop, queue, cache, archive and recursive traversal needs a limit or a justified streaming strategy. Measure before optimizing, keep workloads stable, and compare like-for-like builds. Report warm-up, variance and the measurement environment. A fast microbenchmark does not prove application responsiveness, and a successful build does not prove runtime performance.

### Compatibility and integration

List the supported operating systems, architectures, compilers, runtimes and external tools. Distinguish required dependencies from optional integrations. Version contracts and define migration behavior before changing persistent formats or public interfaces. A compatibility adapter must reject unsupported inputs clearly; it must not silently reinterpret them. If a provider is optional, the core path should remain understandable and testable without it.

### Verification strategy

Use the narrowest test that can prove a claim, then add broader evidence where integration risk requires it. Unit tests check local rules; contract tests check boundaries; integration tests check real adapters; acceptance tests check user-visible outcomes; regression tests preserve previously fixed behavior. Static analysis, fuzzing, sanitizers and runtime tests answer different questions. Name each command and its scope. Never describe a partial suite as the complete project test suite.

### Interface quality and accessibility

A finished interface covers more than its default screen. Specify loading, empty, error, disabled, success, interrupted and permission-denied states. Preserve keyboard access, visible focus, readable contrast, meaningful labels, scalable layout and localization. Do not use decoration as a substitute for hierarchy. Screenshots should show a real state with enough context to understand the task; they must not hide errors, exaggerate capabilities or use fabricated telemetry.

### Release and change discipline

A release candidate needs a version, a change summary, a build recipe, tests, artifact inventory, checksums and known limitations. Keep signing separate from building; signing secrets belong only in the release environment. Record whether optional credentials or integrations were skipped. For a migration, describe the old format, the new format, the rollback path and the compatibility window. Do not label an artifact stable merely because it was uploaded.

### Review and contribution

Make changes small enough to review, but complete enough to prove. A pull request should explain the user or maintainer problem, the chosen boundary, compatibility impact, risk, tests and evidence. Update documentation with behavior changes. Keep generated files reproducible and explain their source. Remove obsolete examples only after references and consumers are migrated. Reviewers should be able to trace each important claim to a changed file or an executed check.

### Documentation and maintenance

Treat documentation as an interface. Use stable headings, working relative links, explicit prerequisites and commands that start from a stated directory. Mark platform-specific steps. Separate current behavior from proposals and historical notes. When a command fails, give the likely cause and the next diagnostic step rather than promising a universal fix. Keep the README focused on orientation; link to deeper guides for exhaustive detail.

### Visual evidence policy

Brand covers are identity artwork. Architecture illustrations are diagrams. Interface concepts are prototypes. Only a captured application frame from a real build is a screenshot. Keep these categories separate in filenames, alt text and captions. A published capture should note application version, commit, OS, rendering or media backend, sample data and capture date. Do not publish secrets, private customer data or a fabricated state.

### Maintainer hand-off

A new maintainer should be able to find the canonical entry point, run the smallest meaningful check, locate the architecture map, understand the security boundary, reproduce a reported failure and identify the next safe change. If any of these steps depends on private knowledge, add the missing explanation or a script that makes the operation repeatable. A project is not maintainable merely because its code compiles on one developer machine.

### Operating principle

Prefer explicit contracts over folklore, measurements over adjectives, evidence over confidence and recoverable behavior over hidden magic. Keep the repository honest: implemented work is described as implemented, uncertain work is labelled as uncertain, and missing evidence is recorded as missing. This field guide is a quality standard for ongoing work, not a certificate that every item is already satisfied.

### Control catalogue


#### 01. Mission and non-goals

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 02. Capability maturity

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 03. Source of truth

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 04. Module ownership

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 05. Public API

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 06. Internal API

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 07. Data model

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 08. Schema versioning

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 09. Serialization format

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 10. Input parsing

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 11. Input validation

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 12. Default values

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 13. Resource limits

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 14. Numeric bounds

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 15. Filesystem paths

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 16. Permission model

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 17. State machine

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 18. Lifecycle transitions

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 19. Concurrency

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 20. Locking strategy

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 21. Cancellation

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 22. Retry policy

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 23. Deadlines and timeouts

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 24. Deterministic ordering

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 25. Seed management

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 26. Clock sources

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 27. Randomness

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 28. Persistence

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 29. Atomic writes

Set a measurable budget and name the measurement environment. Avoid unbounded queues, caches and recursion; report variance and compare only equivalent builds and workloads.

#### 30. Recovery

List supported platforms, toolchains and versions. Define compatibility, migration and deprecation rules; label experimental paths separately from stable behavior.

#### 31. Rollback

Define the owner, accepted inputs, produced outputs, supported states and explicit non-goals. Keep the contract beside the implementation and link a test that checks it.

#### 32. Error taxonomy

Validate untrusted input before side effects. Apply size, time, path and permission bounds; require explicit authorization for destructive or remote actions; fail closed when authority is missing.

#### 33. Diagnostic codes

Name the observable acceptance signal and keep its test deterministic. Record the command, environment and outcome; a green unit test does not certify a different integration or release lane.

#### 34. Logging policy

Specify state transitions, idempotency, concurrency, cancellation and recovery. Never infer completion from a request being accepted; reconcile the final state with the authoritative source.

#### 35. Privacy boundaries

</details>

---

> “根基稳，则万用可立。”
>
> When the foundation is sound, every capability can stand.
## DAK Shell for Windows, Linux, macOS and Android

DAK Shell extends the DAK visual identity to other operating systems as an installable companion experience. Desktop builds reuse the native Qt 6 Mora host; Android has a separate HOME launcher application. These are user-space companions, not replacement kernels, system shells, firmware images or privileged compositors.

| Platform | Package | Install path |
|---|---|---|
| Windows 10/11 | [dak-shell-windows-x64.zip](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-windows-x64.zip) | Extract and run `install-windows.ps1` for a no-admin user-local install |
| Linux (Ubuntu/Fedora/Arch) | [dak-shell-linux-x64.tar.gz](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-linux-x64.tar.gz) | Extract, install Qt 6 runtime dependencies and run `launch-dak-shell.sh` |
| macOS 12+ | [dak-shell-macos.zip](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-macos.zip) | Move the complete extracted folder to Applications and open the `.app` inside; keep its Mora runtime folders beside it. |
| Android 12–14 | [dak-shell-android-universal-debug.apk](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-android-universal-debug.apk) | Install the preview APK and select DAK Shell as the Home app |

**Release availability:** these versioned asset links become active after the first `dak-shell-v0.1.0` tag passes the cross-platform workflow and its assets are published. Until then, use the [DAK Shell release list](https://github.com/Ivan-VHS/DAK/releases?q=dak-shell); no platform installer is claimed to be published yet. The Android artifact is a debug-signed preview, not a Play Store/F-Droid production package.

Three themes are generated from one source of truth: Sovereign Dark, Plasma Night and Crimson Alert. Mora applies a desktop preset through `DAK_SHELL_THEME=sovereign-dark`, `plasma-night` or `crimson-alert`; Android lets you cycle themes in the launcher. Build and verify outputs with `node tools/dak-shell/build-theme-tokens.mjs` and `node tools/dak-shell/test-theme-tokens.mjs`; prepare local Mora runtime QSS with `node tools/dak-shell/prepare-local-themes.mjs`. Installation requirements, platform boundaries, package instructions and maturity gates are in [DAK Shell platform guide](docs/platform-shells/README.md).

DAK Shell is distinct from [DAK Anthem](docs/DAK_ANTHEM_MOBILE_OS_V1.md): Anthem remains the separate mobile OS product; the Android DAK Shell launcher is an optional application for an existing Android installation. Mora and platform-native window managers remain in charge of desktop session integration.
