# AETHER-2X — DAK kernel power integration v1

**Status:** freestanding C11 policy manager and read-only ACPI/SMBIOS/CPUID inventory are integrated into the x86_64 Stage 1 source graph. A guarded x86_64 `HLT` callback is available to a future qualified APIC/timer backend. Boot initializes the policy manager but registers no privileged power or idle adapter; automatic apply remains disabled. Full CI/QEMU and physical-hardware qualification are still pending.

## What is implemented

- DAK-owned kernel ABI in `kernel/include/duckos/power.h`.
- Bounded, allocation-free policy manager in `kernel/power/power_manager.c`.
- Normalized CPU, memory, thermal, I/O and battery telemetry with explicit validity bits. Missing metrics are never converted to zero.
- Deterministic Balanced, Eco, Ultra Survival, Performance and Thermal Guard selection, with thermal priority above responsiveness and battery-saving actions.
- Bounded timer slack limited to DAK-owned software timers.
- Optional execution budgets limited to explicitly owned non-critical worker groups; arbitrary user processes are never frozen or reprioritized.
- Idle admission checks for runnable/current work, active and pending interrupts, locks, preemption, DMA leases, activity blockers and the next wake deadline.
- Capability-bearing transactional policy callback. Automatic apply is disabled by default; non-automatic application requires explicit confirmation. Adapter failure preserves the last applied profile and sets the fail-safe state.
- Pure Reaper policy and positive/negative fixtures in `policy/specs/kernel/power_management.rpr` and `policy/tests/power_management_tests.rpr`.
- Read-only firmware parser in `kernel/firmware/firmware_inventory.c`. It consumes Limine Base Revision 6 RSDP and SMBIOS pointers, checks HHDM-to-physical conversion, validates every table range against mapped memory types, checks ACPI/SMBIOS checksums and lengths, inventories XSDT/RSDT, MADT APIC/x2APIC processor records, IO-APIC records, FADT hardware-reduced/Low-Power-S0 flags and SMBIOS structure records.
- The boot memory map now distinguishes `DAK_MEMORY_RESERVED_MAPPED` from generic `DAK_MEMORY_RESERVED`, so firmware parsing does not trust arbitrary reserved ranges.
- Existing CPUID probe is now included in the Stage 1 image and reports read-only vendor/family/model/feature inventory. It does not read or write MSRs.
- Guarded x86_64 idle callback in `kernel/arch/x86_64/power_idle.c`. It admits shallow HLT only when the CPU has a declared LAPIC, armed local timer and wake-IPI route, the caller enters with IF clear, and a trusted callback revalidates the wake deadline immediately before `sti; hlt; cli`. Deep C-states are rejected.
- CMake targets and regression fixtures for policy, ACPI/SMBIOS parsing and idle-admission logic; the freestanding ISO object graph includes the new sources.

## Runtime and hardware boundaries

The current boot path still admits only BSP 0. It does not initialize a production APIC timer/IPI scheduler path, start application processors, or register a platform power adapter. Firmware topology is inventory only; it does not start or stop CPUs.

The x86_64 HLT callback is executable code, but remains unavailable until a trusted platform driver sets per-CPU readiness masks and supplies a revalidation callback. The current boot path never sets those masks. This prevents the kernel from halting with no guaranteed interrupt-based wake path. HLT is the only implemented idle instruction; C-state selection/deep idle remains unsupported.

No real frequency/voltage/thermal write driver is included. The generic processor-control ABI remains capability-gated and is not evidence that an adapter exists. AETHER-2X does not write MSRs, SMU/PMIC mailboxes or undocumented firmware interfaces.

There is no custom Ring -1 hypervisor, VM-exit IRQ gate, generic IRQ coalescer, undervolting controller, machine-check-triggered voltage adjustment, PCIe L1.2 controller, NVMe write-back filter, NDIS/XDP network filter, GPU/display panel self-refresh controller or NPU predictor in this patch. Each needs a platform-specific driver, explicit capability, rollback path and independent hardware qualification.

## Why parts of the supplied design remain constrained

- IRQ coalescing cannot delay keyboard, pointer, audio, timer, storage-completion or network events using a generic 16–250 ms window. It can break deadlines and real-time audio. DAK has no qualified device-aware interrupt-routing backend.
- Automatic undervolting is not enabled. Corrected machine-check events are not a universal real-time stability oracle for each voltage domain; undocumented writes risk data corruption and boot failure. Only verified vendor interfaces with range checks, provenance and rollback can be considered.
- Blanket process freezing is excluded. Lock ownership, futex/IPC dependencies and device waits are not comprehensively represented in the current runtime. Policy can target only DAK-owned non-critical worker groups.
- Arbitrary filesystem write-back buffering is excluded until a crash-consistent journal, flush barriers and power-loss-protection evidence exist.
- ACPI/SMBIOS discovery is read-only. The parser does not interpret AML methods or execute firmware methods, and the FADT flags are capability evidence—not authorization to enter a sleep state.

## Verification state

Host tests now cover power-profile priority, missing/invalid telemetry, stale and superseded decisions, owned-worker scope, explicit apply/adapter rollback, ACPI RSDP/XSDT/MADT/FADT checksums and bounds, SMBIOS 2.x/3.x entry points and structure terminators, and HLT admission guards. The committed-source CMake/CTest, freestanding ISO, BIOS/UEFI QEMU and Reaper interpreter results must be read from the current PR checks; they have not been marked passed in this change log.

No physical-device test or measured battery-life result is claimed. The 50–62% energy reduction and 2.4–2.6x battery-life figures in the supplied specification remain unverified targets.

## Remaining qualification stages

1. Complete the branch CI CMake/CTest and strict freestanding builds; fix every failure.
2. Build Stage 1 ISO and pass BIOS/UEFI QEMU smoke tests with firmware inventory logs.
3. Validate ACPI revisions, MADT variants, truncated firmware maps and SMBIOS edge cases across QEMU versions and physical firmware.
4. Add ACPI/APIC discovery and per-CPU setup, then a verified timer/IPI wake path before registering the HLT backend.
5. Connect scheduler idle entry to that backend and prove work-arrival wakeups, timer expiry, critical-section exclusions and SMP races.
6. Add read-only platform frequency/thermal provider evidence; keep unsupported values unavailable.
7. Integrate only vendor-qualified frequency/thermal adapters with capability generations, saved prior state and rollback.
8. Add OS battery/thermal/I/O telemetry providers with permission/lifecycle tests and stale-data behavior.
9. Add repeatable power benchmarks on declared hardware/firmware/workloads and report measured energy, latency and confidence intervals.
10. Consider predictive scheduling only after deterministic baselines, privacy review and user consent.
