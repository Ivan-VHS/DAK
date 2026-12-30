# DAK SAM — exact bit and byte accounting

**Contract:** \`dak.sam.bit-ledger.v1\`  
**Source:** \`DAK/kernel/sam_accounting.rpr\`  
**Tests:** \`DAK/kernel/sam_accounting_tests.rpr\`  
**Owner:** DAK kernel policy / Reaper source

## Purpose

SAM (System Accounting Machine) is a single accounting model for digital data inside DAK. It counts **bits and bytes only**. It is not a financial ledger, budget manager, billing system, or economic analytics feature.

Its job is to answer, with exact integer arithmetic:

- how many bits are resident in each memory domain;
- how many bits were allocated and released;
- how many bits are mapped and unmapped in address spaces;
- how much data was read from or written to storage;
- how much data entered or left the network;
- how much data was copied, compressed, or decompressed;
- which object, subsystem and source produced each measurement.

## Measurement model

A SAM event is an append-only record:

\`[sequence, monotonic_tick, domain, object_id, operation, exact_bits, source]\`

The amount in the event is always an exact integer number of bits. Byte-oriented providers use \`ledger_append_bytes\`, which checks overflow before multiplying by eight. Bit-oriented providers use \`ledger_append_bits\` directly.

For any exact bit count:

- whole bytes = \`bits // 8\`;
- remaining bits = \`bits % 8\`;
- storage/display byte ceiling = whole bytes plus one when remaining bits are non-zero.

The ceiling is never substituted for the exact bit count. SAM does not use floating-point arithmetic or silently round a measurement.

## Accounted domains

| Domain | Meaning |
|---|---|
| kernel-memory | Kernel heap and other resident kernel allocations |
| user-memory | Process-owned resident memory |
| shared-memory | Shared resident memory |
| page-cache | Resident filesystem page cache |
| slab | Kernel slab allocations |
| stack | Kernel and process stack allocations |
| page-table | Page-table memory |
| gpu-memory | GPU-resident memory |
| dma-memory | DMA-visible buffers |
| swap | Swap-resident data |
| storage | Block storage I/O |
| network | Network ingress and egress |
| file-cache | File-backed cache |
| runtime | Runtime-owned buffers |
| binary-image | Loaded executable and image data |
| buffer-cache | Block and I/O buffer cache |

Supported operations are resident add/remove, map/unmap, read/write, network rx/tx, copy, compress and decompress. Operations are checked against the domain that owns them; for example, a network receive cannot be recorded as a storage event.

## Integrity rules

- Event sequences are contiguous and unique.
- Monotonic ticks cannot move backwards.
- Event capacity is bounded (maximum 65,536 entries per ledger).
- Every object and source has a non-empty identifier.
- Counters reject overflow; no saturation or wraparound is presented as an exact result.
- A release cannot exceed the live resident amount for its domain.
- An unmap cannot exceed the live mapped amount for its domain.
- The append path also validates resident and mapped balances for the exact domain/object pair, so one process or device cannot release another object's bits.
- The same checks run per domain, so one domain cannot hide another domain's underflow in a global total.
- Corrections are compensating events; history is not silently rewritten.

## Kernel composition

The Reaper contract is placed under \`DAK/kernel\`, imported by \`DAK/system/onecore.rpr\`, and registered in the system composition graph as \`kernel.sam-accounting\`. Service startup is ordered after the accounting policy component.

This is a kernel-owned accounting contract and deterministic event/rollup model. The current Reaper file does **not** itself install allocator hooks, intercept page faults, submit block requests, inspect NIC rings, or read GPU hardware counters. Those measurements must be published by native, capability-checked kernel/provider adapters into the SAM event interface before DAK can claim live machine-wide totals. The tests prove arithmetic, event validation and composition policy, not hardware telemetry or a booted system.

## Conformance

The Reaper reference runtime checks and executes:

- \`DAK/kernel/sam_accounting_tests.rpr\`
- \`DAK/system/onecore_tests.rpr\`
- \`DAK/system/composition_root_tests.rpr\`

The test workflow checks each file before execution and requires its explicit PASS marker.
