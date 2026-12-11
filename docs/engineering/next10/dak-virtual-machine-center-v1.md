# DAK Virtual Machine Center v1 — NEXT-10 forecast

**Task:** Add an executable host-side virtual machine manager to DAK, with QEMU full-system guests and an Android Emulator AVD adapter.
**Branch:** feat/dak-virtual-machine-center-v1
**Status:** In progress; repository changes are being authored through GitHub. A local clone/build environment is unavailable because this execution container cannot resolve github.com.

## Outcome and boundaries

Deliver a versioned VM profile, bounded native configuration validator, Python host orchestration and CLI, safe QEMU argument construction, Android SDK emulator discovery/launch, and a Mora native-host application entry. QEMU remains an external, separately installed dependency; do not vendor its executable or firmware assets. VM execution is host user-space functionality, not a claim that the experimental DAK kernel already has a process, driver or hypervisor stack.

Default guest networking is disabled for QEMU. New machines use qcow2. QEMU snapshot mode is the default; persistent writes require an explicit option. Disk creation and VM launch are explicit user actions. Do not install packages, download guest images, alter firmware, load kernel modules or bridge host networking automatically. Android Emulator AVDs use their configured emulator networking and are documented separately.

## Forecast

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconcile existing VM schema, QEMU user-mode planner, Mora launcher and platform boundaries | Repository reconnaissance prevents duplication of QEMU user-mode support | Source paths and limitations recorded here | Existing status prose may overstate guest-disk support; source inventory is authoritative | High | Verified |
| 2 | Define VM profile v1, resource limits and explicit security defaults | Native and host code need one stable contract | JSON Schema and C header added; schema and C ABI limits agree | Host JSON parser performs its own bounded semantic checks | High | Implemented; CI pending |
| 3 | Implement C11 configuration validator and regression tests | DAK engineering agreement requires a meaningful native C boundary | CMake target and CTest cover valid and invalid profiles | ABI drift; fixed-size v1 struct and exact integer limits | High | Predicted |
| 4 | Implement host QEMU discovery, qcow2 creation and full-system command planning | Requires profile and path validation | qemu-img disk creation, qemu-system argv plan, explicit network, persistent mode and qcow2 COW overlays implemented | QEMU option differences remain subject to target-host boot test | Medium | Implemented; CI pending |
| 5 | Implement explicit VM start/stop lifecycle and stale-process protection | A plan alone is not a working VM | QEMU subprocess lifecycle, process identity checks, logs and fail-closed stop implemented | Windows/macOS identity checks need CI and real-host verification | Medium | Implemented; CI pending |
| 6 | Add Android SDK AVD discovery and launch adapter | Android Emulator has a specialist AVD workflow | Current Android CLI on Linux/macOS, SDK Emulator/ADB fallback on Windows, AVD listing, detached start and stop implemented | Real Android AVD boot and acceleration still need target-host test | High | Implemented; CI pending |
| 7 | Integrate CLI and Mora native VM Center | Makes functionality discoverable and usable | dak-vm console script, Mora catalog entry and Qt action panel added | Native Qt compilation and catalog smoke test pending CI | Medium | Implemented; CI pending |
| 8 | Add hostile-input, process, path, persistence and platform regression coverage | VM manager crosses filesystem/process/host boundaries | Python tests, CTest, schema validation and native catalog assertion added | No local build access; full CI required; target-host tests remain separate | Medium | Implemented; CI pending |
| 9 | Document install prerequisites, guest image sources, Android workflow and recovery | Execution depends on separately installed hypervisors and licensed guest media | QEMU/Android installation, create/install/run workflows, safety and maturity documented; docs index updated | Guest image terms differ; do not redistribute images | High | Implemented |
| 10 | Review PR diff and CI, repair failures, refresh forecast | Delivery must separate implementation from proof | Passing relevant CI or explicit open CI state; PR URL | If CI cannot run, leave PR open and report missing evidence | High | Predicted |

## Known / Inferred / Unknown

**Known**
- DAK is an experimental x86_64 OS foundation; its Stage 1 kernel is not a complete user session.
- Existing DuckBridge QEMU entries are user-mode CPU translators for ELF programs, not full-system VM instances.
- schemas/guest-machine.v1.schema.json exists, but the current tree has no matching full-system VM manager source.
- Mora already has a native host-app catalogue and a Qt native action dispatcher.
- QEMU is a separate executable. Android Emulator manages Android AVDs through Android SDK tooling.

**Inferred**
- QEMU full-system emulation is a maintainable generic backend for desktop guest OS boot.
- Android Emulator is the specialist backend for Android AVDs; a generic Android-x86 ISO remains a separate optional QEMU guest path.
- A host-side manager is the honest first integration target until DAK has a complete kernel process, driver, storage and compositor stack.

**Unknown**
- The target host OS and installed CPU virtualization extensions are not observable from GitHub.
- QEMU, qemu-img, OVMF firmware, Android SDK, Android system images and AVDs are not installed or tested in this execution environment.
- Real guest boot and graphics acceleration cannot be certified until tested on the user's hardware.

## Verification log

- Repository source tree, AGENTS.md and relevant architecture / VM / Mora files inspected through connected GitHub integration.
- Local git clone attempted; failed because the execution container cannot resolve github.com.
- No local CMake, Python suite, QEMU guest or Android AVD run has been performed.
- Draft PR #531 is open. GitHub Actions runs are created for the latest head SHA; they were queued/pending at the last inspection, so no passing CI result is claimed.
