# Pytyliki Linear Resource ABI v1

**ABI module:** `linear_resource.h` / `linear_resource.c`  
**Language:** C11  
**Status:** bounded runtime-enforced owner and borrow registry.

## Handle identity

A handle consists of:
- bounded slot index;
- slot generation;
- unique owner nonce;
- resource kind;
- exact rights mask.

Slot generation identifies the allocation lifetime. Owner nonce identifies the unique logical owner. Move changes the owner nonce without changing the allocation generation, invalidating the old handle. Release invalidates the slot and advances generation; a slot is retired when generation is exhausted.

## Borrow rules

- Shared leases coexist up to the fixed registry bound.
- Exclusive lease requires no active lease.
- Owner read is rejected during an exclusive lease.
- Owner write, move and release are rejected while any lease is active.
- Lease IDs are generation-qualified; closing a lease twice or after slot reuse is rejected.

## Rights

Read, write, execute, release and move are checked on each public operation. The registry does not turn a handle into an OS permission; the platform adapter still needs a trusted capability from DAK or the relevant host.

## Limits

The registry is a C ABI runtime guard. C cannot statically prevent copying the handle struct; the unique owner nonce makes copies stale as soon as one copy moves or releases. Code that bypasses the registry and dereferences raw pointers is outside this protection boundary. Callers must use the registry APIs rather than treating handle fields as authority.

The implementation uses bounded static storage and a short atomic-flag critical section. It is not intended for NMI/interrupt contexts that cannot wait on the lock.
