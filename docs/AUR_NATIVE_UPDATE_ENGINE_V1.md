# DAK AUR Native Update Engine v1

Status: implementation slice; platform adapters and boot-health integration are
not yet certified as a complete end-to-end updater.

DAK owns update execution. Reaper owns the source-language package/update policy
and language contracts. The C11 core is located at aur/ and provides bounded
manifest admission, A/B slot selection, transaction journaling order, boot
confirmation and capped rollback decisions.

## Trust boundary

The manifest is untrusted data. dak_aur_admit calls the supplied trust
adapter; the adapter must verify the canonical serialized bytes, key role,
signature, metadata freshness and revocation against the DAK trust policy.
The C core validates the fixed-size fields, SHA-256 hex encoding, version,
architecture, release sequence, security epoch and payload limits.

## Persistence and boot-control boundary

persist_record must be WAL-backed and return only after durable commit.
arm_boot_slot must atomically publish boot selection. The core persists
BOOT_PENDING before calling it. restore_boot_slot is the fail-safe recovery
path when arming fails or candidate boot attempts are exhausted.

persist_record is also a failure-atomic publication boundary: on failure,
the in-memory record remains at the last successfully persisted phase and the
failed attempt counter is not consumed. A successful mark_slot_good may be
retried when the following CONFIRMED journal write fails, so that adapter must
be idempotent for the same candidate slot.

## Invariants

- The active slot is never passed to the payload writer.
- A signature failure blocks all writes.
- Candidate version and sequence must advance.
- The candidate is verified before PREPARED is journaled.
- BOOT_PENDING is durable before boot selection is armed.
- A candidate is marked good only when the caller confirms the running slot.
- Failed boots are persisted and bounded by an attempt limit.
- A failed persistence call never publishes an uncommitted phase or attempt
  count to the caller's in-memory transaction record.

## Build and test

The library is built as C11 target dak_aur_update; focused tests are registered
as dak-aur-update-contracts when BUILD_TESTING is enabled.

This milestone does not claim a production cryptographic backend, disk writer,
WAL adapter, bootloader implementation, online repository client, DUP archive
extractor, firmware updater or verified QEMU rollback. Those are separate
integration gates.
