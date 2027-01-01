> **Authority:** This is a subordinate technical verification specification. Portfolio priority, sequence and status are controlled exclusively by the [sovereign roadmap](../SOVEREIGN-ROADMAP.md). It preserves detailed kernel hardening acceptance; it is not an independent release plan.

# DAK Core Hardening Specification v1

**Status:** Engineering plan; not a published release.  
**Repository:** `Ivan-VHS/DAK`  
**Release track:** source and bootable-image candidate, x86_64 BIOS/UEFI.  
**Implementation baseline:** C-first; only C and verified Ivan-VHS ecosystem languages may be introduced for new product logic.

## 1. Release objective

Deliver a reviewable, reproducible DAK hardening release that improves the system from boot and kernel boundaries through storage, services, user environment and distribution. The objective is behavioral correctness and verifiable evidence, not code volume.

The requested **50 GB** is treated as a possible distribution-payload target, not a required Git repository size or an instruction to pad an image. A 50 GB release is allowed only if real, licensed, reproducible payloads justify it. Every payload must have an owner, version, provenance, size declaration and SHA-256 digest. The manifest must distinguish source, host tools, firmware/boot assets, optional content and generated artifacts. Empty, duplicate, synthetic or unrelated files must never be added to meet a size target.

## 2. Current baseline and release gate

The DAK repository already includes:
- a Stage 1 x86_64 boot path and boot verification scripts;
- physical/virtual memory, processor and interrupt code;
- scheduler and capability-ledger components;
- kernel invariants and event-journal foundations;
- an AUR C11 update transaction library with a CTest target;
- Reaper policy sources and Pytyliki ownership boundaries;
- Mora and service architecture contracts.

The Stage 1 path, host-side tools, policy contracts and native privileged providers have different maturity levels. They must not be described as one complete OS capability. A contract or policy plan is not proof that a privileged provider is implemented.

The last observed `ivhs-ecosystem-release.yml` run on the audited `main` commit concluded with failure. The available GitHub run metadata did not expose the job-level cause. Therefore:
1. do not publish a stable release from that baseline;
2. land hardening through a reviewable pull request;
3. inspect and resolve the actual failing CI step;
4. require the repository's relevant CI, CTest, boot-image and QEMU checks to pass;
5. produce artifacts only from the exact reviewed commit;
6. attach SHA-256 manifests and release provenance;
7. publish a candidate first; promote only after acceptance.

## 3. Fifteen hardening tracks

The tracks cover all architectural levels. They are not a claim that all subsystems are implemented by this change.

| Track | Scope | Primary acceptance evidence | Maturity rule |
|---:|---|---|---|
| 01 | Verified boot and boot-chain integrity | Signed manifest validation, rollback policy, BIOS/UEFI boot tests | No unverified image may be promoted |
| 02 | Physical and virtual memory | Range-overflow, ownership, permission and allocator tests | Reserved/MMIO memory never enters free RAM |
| 03 | CPU and scheduler | State-transition, affinity, starvation and SMP-startup tests | CPU state changes require startup evidence |
| 04 | Interrupt and event ingress | IRQ-context, bounded-queue and event-loss tests | Blocking work stays outside hard IRQ context |
| 05 | Driver and device lifecycle | ABI, resource, DMA and failure-path tests | Device access requires bounded authority |
| 06 | Syscall and DABI64 boundary | ABI compatibility and malformed-pointer tests | User pointers are validated before dereference |
| 07 | Security and capabilities | Rights attenuation, revocation and isolation tests | Unknown authority is denied |
| 08 | IPC and shared memory | Queue bounds, channel teardown and ownership tests | Every message and shared region is bounded |
| 09 | Storage, VFS and WAL | Crash injection, replay and consistency tests | Durable intent precedes published state |
| 10 | Network core | Packet-boundary, queue and reconnect tests | Untrusted packet lengths are checked |
| 11 | Mora Shell | Parser, authorization, undo and command-contract tests | Privileged commands require explicit authorization |
| 12 | Service lifecycle and AETHER-PULSE integration | Dependency, restart, timeout and resource-bound tests | Descriptive contracts do not imply a running daemon |
| 13 | Diagnostics and recovery | Panic-path, crash-record and recovery tests | Failure evidence must survive when storage is available |
| 14 | Update and package transactions | Signature, anti-rollback, A/B, durable journal and recovery tests | Interrupted updates recover to a known bootable slot |
| 15 | Quality, supply-chain and release integrity | CTest, static checks, reproducible build, checksums and provenance | No release without green required gates |

## 4. Immediate implemented scope

The first change set is deliberately narrow and addresses the existing AUR C11 transaction plus one proven build-contract mismatch:
- bound-check the architecture policy before comparing it;
- restore the in-memory phase when durable phase persistence fails;
- restore the in-memory boot-attempt counter when persistence fails;
- validate persisted transaction identifiers, sequence, slot pairing and attempt bounds;
- expose a dedicated rollback-retry operation for interrupted recovery;
- require idempotent restore/mark-good platform callbacks;
- add regression tests for malformed state and journal/boot-control failure paths;
- correct the existing DABI64 desktop test's stale operation constant to match the canonical Reaper system-operation enum.

No disk, firmware, boot-slot or device operation is executed by this planning document. The C library continues to call narrow platform callbacks; the real provider must independently enforce trusted signatures, durable WAL and boot-control semantics.

## 5. Language and repository boundaries

- C is the foundational implementation language for native DAK mechanisms and system-critical paths.
- Reaper may be used for DAK-owned policy and orchestration only where its current toolchain and runtime support are verified.
- Pytyliki may be used for bounded low-level mechanisms only where its current toolchain and adapter contracts are verified.
- Oplague, Ventu and Ynifed may be selected only after their repository specifications, compiler/runtime support and ABI adapter are verified for the intended component.
- Do not introduce third-party implementation languages for new product logic.
- Do not move DAK OS ownership into a language/toolchain repository.
- Preserve existing compatibility code until equivalent behavior and a migration gate are demonstrated.

## 6. Release packaging contract

A release payload must contain:
1. a versioned release manifest;
2. exact source commit and submodule pins;
3. build/toolchain provenance;
4. the bootable image and source distribution, when those artifacts pass their gates;
5. per-artifact SHA-256 checksums;
6. licenses and notices for every included dependency;
7. a clear capability/maturity statement;
8. rollback and recovery instructions.

The manifest must state both compressed and uncompressed sizes. The release should not contain opaque, untracked multi-gigabyte files. Large real assets should be separately owned and downloadable where practical.

## 7. Acceptance gates

A release candidate is eligible only when:
- focused AUR C11 tests pass;
- relevant repository CMake/CTest and static checks pass;
- Reaper/Pytyliki policy and conformance checks pass where affected;
- boot image builds successfully;
- QEMU BIOS and UEFI smoke tests pass on the stated machine profile;
- release manifests and submodule pins validate;
- artifact checksums verify after packaging;
- the complete diff has been reviewed;
- the previous release workflow failure has been diagnosed and resolved;
- the release notes distinguish completed code from planned tracks.

A stable release additionally requires signing/provenance and any hardware-specific evidence promised by its release label.

## 8. Rollback

Keep the previous known-good release unchanged. For system updates, write durable transaction intent before boot-control publication, use inactive-slot staging, verify the candidate payload before arming, and retain the previous slot until a successful boot confirmation is durably recorded. Recovery must be idempotent and retryable. A failed journal write must not expose a newer transaction state in memory.
