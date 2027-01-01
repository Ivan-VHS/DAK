# DAK — Portfolio Roadmap 2027

**Task:** 2027-01-01-portfolio-roadmap-auto-realization
**Role:** Canonical OS integration tree: kernel, DABI64, services, platform boundary and Mora desktop.

## Baseline
DAK contains an experimental Limine handoff path, C11 kernel foundation, versioned native interfaces, staged user-space services and Mora Qt/C++20 desktop shell. A host build is not proof of a bootable OS. Kernel mechanisms stay native; Reaper owns policy/orchestration.

## Stages
1. **P0 — Boot and ABI evidence.** Freeze boot records, DABI64 layouts, calling convention, errors, ownership and compatibility. Gate: ABI/layout tests, malformed BootInfo fixtures and reproducible QEMU logs tied to commit.
2. **P1 — Memory/execution core.** Advance physical/virtual memory, heap, page tables, scheduler, process lifecycle and syscall dispatch in dependency order. Gate: isolated tests and declared QEMU profiles.
3. **P2 — Services/IPC/capabilities.** Build lifecycle, supervisor, IPC, grants, quotas and failure recovery. Gate: unauthorized capability, stale handle, restart and cancellation tests.
4. **P3 — Storage/device providers.** Add VFS, package/resource loading and driver/service ABI adapters. Gate: provider conformance and bounded I/O; hardware qualification is separate.
5. **P4 — Mora/app broker.** Complete compositor/window lifecycle, input routing, catalog, accessibility and user-approved sessions. Gate: end-to-end broker tests; Mora never spawns apps around the broker.
6. **P5 — Release qualification.** Reproducible images, provenance, rollback and security review. Gate: clean-room build, signed-manifest verification and declared target boot tests.

## First slice
Publish the boot/ABI dependency map; record existing host and QEMU lanes; select the next ready memory/service slice; add negative tests before new platform surfaces.

## Cross-repository boundaries
Reaper owns system policy and manifests. Pytyliki owns bounded hardware diagnostics. OPlague provides device evidence. HopeYouRise and Potreby consume user-space session contracts. Builder-UPT/SAM own build and delivery evidence.

## Completion
A contract, simulator or desktop host is not a kernel mechanism. Keep experimental, implemented, tested, booted and hardware-qualified states separate.