# Host hardware qualification v1

## Purpose

`pytyliki-hardware-check` is a bounded, executable qualification run against the host on which it is launched. It combines the existing processor profile and measured CPU/memory/matrix workload with an explicit byte-by-byte verification pass over a private heap allocation.

This turns part of the processor and memory work into a repeatable operational check. It does not turn the tool into a board diagnostic, firmware utility or kernel driver.

## Build and run

Configure and build the regular CMake project:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel --target pytyliki-hardware-check
~~~

Run with the conservative defaults:

~~~sh
./build/pytyliki-hardware-check --json
~~~

Windows/MSVC:

~~~powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --target pytyliki-hardware-check
.\build\Release\pytyliki-hardware-check.exe --json
~~~

Options:

| Option | Range | Default | Meaning |
|---|---:|---:|---|
| `--iterations N` | 1–100,000,000 | 5,000,000 | Bounded CPU/integer workload |
| `--memory-mib N` | 1–64 | 8 | Size of the bounded memory workload and subsequent private-heap readback test |
| `--passes N` | 1–32 | 2 | Number of fill/readback passes |
| `--pin-cpu N` | Host logical CPU ID | Not enabled | Temporarily lease affinity for this thread only |
| `--json` | — | Enabled | Emit the versioned JSON evidence record |
| `--help` | — | — | Show usage |

The CLI rejects unknown switches, missing values, negative numbers and values outside the declared bounds. A failed qualification returns a non-zero exit code.

## What the run actually does

1. Reads the host processor profile using the existing native processor discovery API.
2. Executes the bounded CPU/integer, memory and matrix measurement suite.
3. Allocates the requested heap buffer.
4. Writes a deterministic byte pattern across the entire allocation and reads every byte back to verify it. Each pass uses a different pattern.
5. Computes a checksum and records the number of bytes verified, completed passes and elapsed time.
6. When `--pin-cpu N` is supplied, checks whether the selected logical CPU is allowed for the current thread, saves the previous affinity, applies the temporary affinity, and restores it before return.

The memory result is a test of the active host memory path visible to this process. Cache hierarchy and platform memory management remain in that path; this is not a direct electrical test of DRAM chips, an ECC qualification, a thermal-stability run or a guarantee against intermittent faults.

## Side-effect boundary

The only intentional writes are to memory allocated and owned by the process. The optional affinity lease changes only the calling thread and is restored before the command returns. If restoration fails, the command reports `affinity-restore-failed` and exits unsuccessfully.

The command does **not** write:

- physical or device MMIO registers;
- DMA descriptors or buffers owned by a device;
- PCI configuration space;
- CPU MSRs, voltage, frequency or power-control registers;
- firmware, UEFI variables, flash or device firmware;
- kernel drivers, package state or persistent host settings.

It does not install a driver, map arbitrary physical addresses, off-line CPUs or change the system-wide scheduler.

## JSON evidence

The report uses schema `pytyliki.hardware-qualification.v1`. It records:

- CPU architecture/model/vendor, logical processor count, memory summary and selected ISA flags;
- requested workload parameters and CPU/memory/matrix timing plus benchmark checksum;
- allocated and verified memory bytes, pass count, memory checksum and mismatch offset;
- whether affinity was requested, applied and restored;
- which host effects completed, whether the heap test started and whether all readback passes completed;
- explicit flags showing the boundary of host effects.

A successful report is evidence only for the exact host, build, configuration and run that produced it. Timings are observations, not a universal performance score.

## Build and test integration

The target is built by CMake and installed as `pytyliki-hardware-check`. CTest includes:

- a native API test that performs a small active CPU and memory run;
- bounds rejection tests;
- a rejected out-of-range affinity request;
- a CLI smoke test that emits the versioned report.

The existing fake MMIO backend remains a test backend. This release does not claim a physical MMIO, DMA, PCI, sensor or firmware provider.

## Next hardware layers

The next device-specific stages require a named machine or peripheral, vendor documentation, a documented register map, bus ownership, safe reset/recovery behavior and a platform-specific test target. Discovery can then be added read-only first. Any later write-capable provider must be separately capability-gated and must have exact-device targeting, explicit authorization, bounded operations, post-state verification, audit evidence and recovery.

For OS integration, DAK remains the kernel/product owner. Pytyliki supplies a bounded native mechanism through a versioned contract; it does not bypass DAK kernel authority.
