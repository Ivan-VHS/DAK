# Duck — Nest Kernel-to-Session Atlas 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![Duck — Nest Kernel-to-Session Atlas 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

The product is Duck. `DAK` is only the historical GitHub repository slug. This atlas turns the Nest architecture into an auditable capability ladder and prevents host-side mockups from being described as native operating-system features.

**Design thesis:** Every claim about Duck must point to a boot, kernel, service or native-session capability that passed.

## Proposed capability package

### 1. Boot Evidence Ledger

Give each boot stage a versioned record: loader identity, boot protocol version, memory-map validation, image digest, reserved regions, allocator state and panic/failure reason. Keep the early journal bounded and explicitly single-writer until a stronger concurrency model exists.

**Acceptance direction:** A successful emulator boot is evidence for that exact target/configuration, not proof of a complete OS.

### 2. Kernel Invariant Map

Track memory ownership, physical/virtual mappings, interrupt state, scheduler transitions, syscall entry/exit, user/kernel separation and panic behavior as independently testable invariants.

**Acceptance direction:** Do not mark process isolation or syscall security complete until boundary tests exercise real untrusted user mode.

### 3. Capability Ledger and DABI64

Make every privileged service call consume an explicit capability/handle checked at the kernel boundary. Define ownership, scope, revocation and audit behavior. Keep ELF loading, ABI versioning, argv/environment setup and syscall tables in separate contracts.

**Acceptance direction:** A user-space declaration or unvalidated integer is not authorization.

### 4. Device Fabric and User Services

Introduce driver contracts with bounded messages, explicit memory ownership and DMA rules. Keep device discovery separate from authority. Add IPC and service lifecycle only after scheduler and process primitives are stable.

**Acceptance direction:** Never expose unrestricted MMIO or DMA from ordinary application context.

### 5. Mora Native Session Gate

Treat compositor, input routing, window management, graphics acceleration and session services as a chain of prerequisites. Label Qt host desktop, browser shell and mobile PWA as host-side tools until the kernel actually owns the session.

**Acceptance direction:** A preview screenshot or host-shell launch is not evidence of a booted Duck desktop.

## Versioned contracts to define

- `duck.boot-info.v1` freezes validated boot data and reserved-memory ranges.
- `dabi64.v1` defines calling convention, object/loader requirements, syscall envelope and version negotiation.
- `capability.v1` defines subject, object, operations, scope, lifetime, revocation and audit reference.
- `driver-abi.v1` defines probe, bind, resource ownership, interrupts, DMA and teardown states.
- `native-session.v1` declares kernel, compositor, display, input and process prerequisites for Mora.

## Verification and quality gates

1. Reproducible QEMU boot matrix with captured firmware, loader, image and command-line metadata.
2. Allocator/page-map property tests for overflow, overlap, alignment and reserved regions.
3. Fault injection for invalid boot metadata and incomplete hardware initialization.
4. Privilege-boundary tests for invalid capability, stale handle, wrong scope and revocation.
5. ELF loader tests for malformed headers, segment bounds, permissions and entry points.
6. Driver tests for DMA bounds, interrupt teardown and resource release.
7. Session tests distinguishing host desktop previews from native Duck compositor sessions.

## Non-negotiable boundaries

- Product name: Duck. Do not use the repository slug as a user-facing OS name.
- Never imply host Qt/browser UI is a native Duck session.
- Do not claim Windows-game compatibility, GPU acceleration or full DABI64 enforcement until the exact paths are tested.

**Cross-repository ownership:** Reaper owns the language and Duck target backend. OPlague owns offline device/driver package intelligence. Pytyliki owns read-only performance evidence. Duck owns the kernel and privileged service enforcement.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Make boot-stage evidence deterministic and documented.
2. Validate DABI64 and capability checks on one end-to-end user-mode path.
3. Progress to VFS/IPC/services, then gate Mora on graphics and input proof.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the DAK repository by the Ivan-VHS ecosystem content pass.*
