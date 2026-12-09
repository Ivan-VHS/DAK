# AETHER-2X kernel power — NEXT-10 execution forecast

## Outcome

Integrate a safe, testable OS-level power foundation into DAK while preserving the existing boot handoff, processor-control ABI and fail-closed hardware boundary. Hardware writes stay unavailable until a concrete driver is qualified.

## Evidence-backed horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---|---|---|---|---|
| 1 | Inspect DAK kernel, build graph, power contracts and hardware boundary | Scheduler, processor-control plane, boot script, Limine protocol and AETHER-PULSE separation inspected | Existing boundaries confirmed / High | Verified |
| 2 | Add freestanding C11 power-manager ABI and implementation | Fixed-size descriptors, no allocation, missing-metric handling, telemetry sequence and latest-decision guards | Caller owns single-writer serialization / High | Implemented; committed-source compile pending |
| 3 | Add power-manager regression suite | Profile priority, observe-only default, invalid/missing samples, stale/superseded decisions, owned-worker scope, transaction failure and idle checks | Host tests do not prove hardware behavior / High | Implemented; CTest pending |
| 4 | Integrate manager in CMake and freestanding image | Dedicated targets/tests and explicit C object compile/link graph | Build graph consistency / High | Implemented; CI build pending |
| 5 | Initialize safely during Stage 1 boot | No adapter registered, auto-apply disabled, explicit serial status | No power changes during boot / High | Implemented; QEMU pending |
| 6 | Add pure Reaper policy and fixtures | No privileged calls; deny/allow boundaries and configured timer ceilings tested | Interpreter compatibility / Medium | Implemented; Reaper CI pending |
| 7 | Publish subsystem ownership and limits | Clear policy/backend distinction, no unsupported capability claims | Documentation drift / High | Verified |
| 8 | Add firmware topology and read-only provider inventory | Limine RSDP/SMBIOS pointers validated against typed mapped ranges; ACPI checksums, XSDT-to-RSDT fallback, duplicate MADT APIC-ID rejection, APIC/x2APIC records, IOAPIC count, FADT flags, SMBIOS 2.x/3.x and truncated-record bounds covered by fixtures | Firmware diversity and CI evidence / Medium | Implemented; CTest/QEMU pending |
| 9 | Add scheduler idle entry and platform backend | HLT admission requires LAPIC-ready, local timer armed, wake-IPI ready, IF-clear entry and final scheduler/wake revalidation; QEMU and SMP tests required | APIC/timer/IPI and scheduler call site not yet implemented / Low | Partially implemented: gated HLT backend added; runtime registration blocked |
| 10 | Qualify frequency/thermal/I/O adapters and benchmark | Vendor-supported interfaces, versioned capability grants, rollback, fault injection and repeatable energy tests on physical targets | No adapter/hardware matrix available / Low | Blocked: contract only; no hardware writes or benchmark claims |

## Known / inferred / unknown

**Known:** DAK has a freestanding x86_64 Stage 1 boot entry, C11 kernel build graph, bounded scheduler, processor-control contract and Limine Base Revision 6 handoff. The boot path admits BSP 0 only and does not yet run a production APIC timer/IPI scheduler. Read-only firmware discovery and a gated HLT callback are now in the branch. The callback is not registered at boot.

**Inferred:** the ACPI/SMBIOS inventory can safely be consumed during boot when every HHDM-derived or firmware table range is checked against the Limine memory map. The HLT instruction is safe to expose as a backend only after the per-CPU timer and wake-IPI route are independently qualified and revalidated with interrupts disabled.

**Unknown:** actual firmware table quality and ACPI topology across physical targets; which CPU idle states and vendor frequency/thermal interfaces are exposed; the availability and accuracy of battery and I/O pressure providers; and measured energy benefit under real workloads.

## Execution record

- Repository: `Ivan-VHS/DAK`
- Branch: `feature/aether-2x-kernel-power`
- Pull request: [#477](https://github.com/Ivan-VHS/DAK/pull/477)
- Added firmware inventory: `kernel/firmware/firmware_inventory.c`, `kernel/include/duckos/firmware.h`.
- Added gated idle path: `kernel/arch/x86_64/power_idle.c`, `kernel/arch/x86_64/power_idle.h`.
- Added regression fixtures: `tests/test_firmware_inventory.c`, `tests/test_power_idle.c`, plus updates to `tests/test_boot_info.c`. Firmware fixtures now include invalid-XSDT fallback to a valid RSDT, duplicate enabled APIC-ID rejection and truncated SMBIOS-record boundary handling.
- Latest branch checks must be read before calling the CMake, Reaper, ISO or QEMU gates passed. Actions are currently not recorded as complete in this execution record.
- No physical hardware adapter, undervolting operation, deep C-state implementation or battery benchmark is claimed complete.

## Next execution sequence

1. Complete the current GitHub CMake/CTest, schema/Reaper and freestanding ISO runs; fix source/build/test failures.
2. Pass QEMU BIOS/UEFI boot and verify ACPI/SMBIOS log handling when firmware data is present or absent.
3. Add parser fixtures for XSDT/RSDT fallback, corrupt root/checksum, duplicate MADT IDs, oversized table lengths, truncated memory-map coverage and malformed SMBIOS strings.
4. Add ACPI APIC topology handoff into a separate SMP bring-up plan; do not launch APs until their GDT/IDT/stacks/per-CPU data and scheduler admission gates pass.
5. Add Local APIC and timer driver with an explicit wake-IPI contract and bounded interrupt handlers.
6. Add scheduler idle entry which revalidates queues, timer and wake path with interrupts disabled; prove no lost wakeups.
7. Add read-only CPU/frequency/thermal provider inventory with unavailable-state semantics.
8. Add vendor-qualified frequency/thermal adapters only after physical-target validation, explicit capabilities and rollback.
9. Add battery and I/O telemetry providers with consent, source provenance and lifecycle tests.
10. Run reproducible energy/latency benchmarks on physical hardware; publish data before adjusting policy thresholds or claiming improvements.
