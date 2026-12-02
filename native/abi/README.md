# DAK Driver ABI v1

The public C header currently lives at `include/duckos/driver.h`. The `duckos` include namespace is a legacy compatibility identifier retained by the current source tree; the canonical product and architecture name is DAK.

The header defines fixed-width fields, explicit structure sizes, major/minor negotiation, capability flags and stable numeric status values.

## Compatibility rules

1. A driver declares the ABI major it was built against. A major mismatch is a hard rejection.
2. A minor version may append fields only to the end of a structure. Consumers must check `struct_size` before reading optional fields.
3. Reserved fields must be zero. Unknown capability bits and operation codes must be safely rejected or ignored according to the contract.
4. Kernel addresses are never accepted from untrusted user space as raw pointers. `buffer_token` is an opaque handle that a future kernel implementation must validate against the calling process.
5. Driver callbacks must not block indefinitely. Cancellation, DMA mapping, IRQ delivery, IOMMU policy and hot-unplug semantics require separate reviewed specifications.

## Implementation status

This is an ABI header and compatibility contract only. The current Stage 1 bring-up kernel has no ELF module loader, symbol resolver, complete device model, syscall table, interrupt subsystem, DMA API or driver manager. No third-party kernel module can be loaded. OPlague remains a read-only host/device inspection project until those native facilities exist.
