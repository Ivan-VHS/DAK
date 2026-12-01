# DuckOS toolchain conformance adoption v1

**Host repository:** `Ivan-VHS/DAK`  
**Contract:** `duckos.toolchain-conformance.v1`  
**Status:** candidate upstream contracts; not yet adopted into the DAK submodule pins

This document connects the Reaper policy/planning profile, Pytyliki ABI/layout profile, DAK kernel boundary and Repository OS artifact lifecycle without collapsing their authorities.

## 1. Upstream contracts

The candidate references are machine-recorded in [`federation/toolchain-conformance.v1.json`](../federation/toolchain-conformance.v1.json) and validated by `tools/validate_toolchain_conformance.mjs`.

- **Reaper Plan IR v1:** policies, constraints, dependency graph, node lifecycle, resource budgets and compatibility requirements.
- **Pytyliki ABI layout v1:** deterministic scalar/array/struct/union layout, offsets, alignment and diagnostics.
- **Pytyliki target profile v1:** x86_64 LP64, little-endian, SYSV64, ELF64, freestanding and no allocator.

The upstream references are marked `candidate` until their PRs are merged and the DAK submodule pins are deliberately advanced. A branch SHA in this manifest is review evidence, not a release pin.

## 2. ABI boundary

The baseline Pytyliki target describes the System V AMD64 function-call ABI (`SYSV64`). DAK's process/kernel contract is `DABI64`. These names are not aliases and are not interchangeable.

A SYSV64 object must not be loaded as a DABI64 kernel artifact merely because both are 64-bit x86 objects. DAK requires an explicitly qualified recompile target or reviewed ABI adapter before kernel admission. The DAK DABI64 Reaper contract validates call-frame descriptors and process-state transitions; it does not prove that an arbitrary ELF object obeys the DAK ABI.

The x86_64 freestanding profile also disables the red zone and allocator by default. A hosted object or object compiled with an incompatible target profile is rejected before packaging/admission.

## 3. Authority and execution

- A Reaper Plan IR node may request a capability; it cannot issue or grant one.
- A Pytyliki target profile may declare a capability ceiling; it cannot grant access to a device or address range.
- The DAK capability broker is the authority for grants, and a trusted DAK driver/platform adapter performs hardware operations.
- A declared `phys`, `virt`, `mmio`, `port` or `dma` domain is not a mapping, pointer conversion, bus transaction or DMA authorization.
- DAK's current Pytyliki federation mode remains pinned, user-space and non-autonomous. An initialized submodule is not a loaded driver or kernel service.

## 4. Repository OS hand-off

Repository OS must preserve the distinction between **engineering repositories** (Git source, RFCs, specifications, tests and provenance) and **package repositories** (versioned packages, immutable artifacts, indexes and signatures).

The lifecycle is:

`Source/Git → Build → Package → Artifact → Publish`

At every hand-off, retain at least the source commit, Reaper Plan IR schema/version, Pytyliki ABI-layout schema/version, target profile, output SHA-256 and provenance record. Artifact publication is blocked when the source revision, ABI/target contract, test evidence or provenance cannot be reproduced. Publication of an artifact does not grant permission to execute it.

## 5. Adoption gate

The status changes from candidate to adopted only after:

1. both upstream PRs are merged and their final mainline commits are recorded;
2. DAK updates `.gitmodules` and `federation/repositories.v1.json` to those exact commits;
3. CI validates the upstream Plan IR and ABI-layout corpora from the pinned revisions;
4. the SYSV64-to-DABI64 boundary is explicitly compiled/qualified or remains rejected;
5. the Repository OS artifact record carries the required versions, hashes and provenance.

This PR deliberately does not advance the current DAK submodule pins to unmerged feature-branch commits. It records the compatibility boundary and the exact candidate revisions so that adoption cannot happen by implication.
