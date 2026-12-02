# DAK — verifiable boot, capability boundaries and repository lifecycle

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: architecture proposal for bounded implementation stages  
> Authority: DAK engineering agreement and source-backed implementation status

## 1. Target

Move DAK from individually verified subsystems toward one traceable system lifecycle without claiming that a boot foundation is already a complete operating system.

The project identity is **DAK**. New architecture records use DAK as the canonical system name. Existing compatibility labels and third-party names are not renamed implicitly; identity cleanup requires a separately reviewed migration.

## 2. System boundaries

| Layer | Owns | Must not impersonate |
|---|---|---|
| Pytyliki native mechanism layer | boot, memory, processor, device, interrupt and hardware-facing primitives | application policy |
| Reaper | typed policy, service contracts, orchestration and user-space behavior | privileged hardware enforcement |
| Kernel | execution, memory and capability enforcement actually implemented in the kernel | desktop policy |
| Native Qt 6 host desktop | host-side windows and local application catalogue | DAK kernel compositor or kernel session |
| Package/release pipeline | reproducible source and image packaging | kernel runtime |

The existing Qt 6 desktop remains a host application. A kernel-to-desktop IPC bridge is **deferred** until a process model, syscall ABI, service supervisor, IPC primitives and session boundary exist. Before then, define message schemas and host-side simulation tests only; do not advertise kernel IPC as operational.

## 3. First implementation slice: boot evidence and failure capture

Introduce a versioned, bounded boot evidence record owned by the boot/kernel boundary:

- protocol and structure version;
- validated bootloader handoff identity;
- normalized physical memory ranges and their types;
- physical-address width and alignment facts when supplied;
- explicitly optional display/firmware metadata;
- source provenance for each imported field.

Validation rules:

1. Validate every pointer, length, count, alignment and integer range before dereference or arithmetic.
2. Preserve unknown memory-map entries instead of coercing them into usable RAM.
3. Detect overlapping and overflowing ranges; apply documented precedence rules before allocator admission.
4. Keep the bootstrap allocator monotonic and bounded; reserve all kernel, bootloader, framebuffer and metadata ranges.
5. Do not allocate dynamically in the earliest panic path.

Add an early panic record with a fixed-size header, reason code, CPU/vector context where available, and a bounded message payload. The panic path must not depend on the heap, desktop, filesystem or network. QEMU tests must prove that malformed handoff data fails visibly and that fatal early faults produce a stable diagnostic marker.

The read-only iron_probe collector may inspect declared boot and memory facts. It must never write physical memory, alter firmware state or turn a detected range into authorization to access it.

## 4. Capability admission

Every future privileged operation follows:

~~~text
request -> validate -> authorize -> bound -> execute -> record
~~~

The Reaper policy layer creates a typed request and explains why it is allowed. The Pytyliki/kernel mechanism layer independently checks the actual capability, target, range and resource budget. A policy decision is not an enforcement decision.

No device, memory or driver operation may be admitted only because a Reaper contract says it is permitted.

## 5. Repository OS and release provenance

Model the artifact lifecycle explicitly:

~~~text
Source -> Build -> Package -> Artifact -> Publish -> Index -> Snapshot
~~~

Separate:

- **Engineering repositories:** source, tests, contracts, issues and review history.
- **Package repositories:** versioned distributable packages, signed metadata, dependency indexes and immutable snapshots.

Each build record binds repository identity, source commit, dependency lock/input hashes, build profile, toolchain identity, workflow run and produced artifact digests. Hashes establish content identity; they do not establish publisher identity. Signing and signature verification are separate stages.

## 6. CI acceptance gates

Keep the present Stage 1 scope intact and extend its evidence rather than silently expanding its claims:

- QEMU BIOS and UEFI boot smoke tests for each declared x86_64 profile;
- malformed boot-information fixtures, memory-map overlap and integer-overflow cases;
- allocator boundary and reserved-range tests;
- panic-path marker tests that do not require heap or hosted services;
- deterministic artifact manifest and checksum comparison;
- explicit upload of logs and boot evidence on failure.

A green workflow proves only the configuration and test cases it actually ran. Physical hardware support, SMP, user mode, scheduling, filesystems, drivers and IPC remain separate gates.

## 7. Completion criteria

This proposal becomes implemented only when the record format, validator, panic capture path, regression fixtures and QEMU checks exist in source and pass CI. Keep a source-linked status row for each item. No roadmap checkbox alone may be marked DONE.
