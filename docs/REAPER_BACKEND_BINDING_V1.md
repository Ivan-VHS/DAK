# Reaper Backend Binding v1 — DAK / DuckOS

**Binding:** `RPR-FED-003` · **Adapter:** `dak.os-services`  
**Canonical contract:** [Reaper Backend Federation v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_BACKEND_FEDERATION_V1.md)  
**Machine-readable binding:** `.architecture/reaper-backend-binding.v1.json`

## Responsibility

DAK owns DuckOS service composition: kernel/user-space boundaries, local IPC, supervisor lifecycle, VFS and storage policy. Reaper supplies the typed language-facing service contract and deterministic admission rules. Pytyliki supplies native low-level mechanisms only where a versioned native contract delegates them.

## Service path

`Reaper user-space service contract → DuckOS IPC admission → service supervisor → domain service → VFS / journal adapter`

The IPC contract validates message metadata and mailbox capacity; it is not itself a message transport implementation. The supervisor describes finite restart decisions; it is not a process scheduler. The journal policy describes ordering and recovery decisions; the storage backend must still implement durable flushes and prove recovery on the target media.

## Mandatory invariants

- IPC payload, priority, queue depth and aggregate mailbox memory are bounded.
- Full queues return backpressure rather than unbounded allocation.
- Service restart budgets are finite and clean shutdown differs from crash recovery.
- VFS/storage operations have explicit ownership and path validation.
- Mutations have an explicit commit point, generation or sequence identity, and recovery semantics.
- Kernel-facing capabilities are issued by DuckOS, never by a Reaper source declaration.
- MMIO, DMA, IRQ and physical-device operations remain unavailable without an authorized native adapter.
- Network access remains disabled unless a separate OS product contract enables it.

## Integration maturity

The repository already contains Reaper-authored IPC admission, supervisor and journal contracts and a dedicated Reaper contract workflow. The binding connects those modules to the central backend contract. It does not claim that every service is scheduled, that every file operation is durable, or that the OS has a complete security sandbox.


## ClipVault Reaper binding

ClipVault adds Reaper-owned source contracts for the kernel data model, storage journal, DABI64 admission and MORA desktop view model:

- kernel/reaper-heritage/clipvault_kernel.rpr
- kernel/reaper-heritage/clipvault_storage.rpr
- kernel/reaper-heritage/clipvault_ipc.rpr
- desktop-native/reaper/clipvault_desktop.rpr

The Reaper code defines bounded operations, profile-scoped access, commit receipts, crash-recovery visibility and backpressure. The MORA descriptor is mora/reaper/clipvault.v1.json. Its operation identifiers remain provisional until registered in the authoritative Reaper System Runtime catalogue.

This is a Reaper reference/VM contract, not an active freestanding kernel service. The current Reaper AOT subset cannot yet lower these collection/module/effect constructs into an ELF kernel module. A writable DAK block/filesystem adapter, trusted DABI64 transport and native MORA renderer remain required before persistent kernel execution can be claimed.
