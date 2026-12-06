# DAK AUR — native update transaction core

This C11 library implements the bounded update admission and A/B transaction
state machine. It is intentionally a platform-neutral core: trusted platform
adapters supply manifest signature verification, durable WAL persistence,
inactive-slot writes, slot verification and boot-control operations.

## Safety ordering

1. Validate bounded manifest fields and SHA-256 digest syntax.
2. Verify the signed canonical manifest through the trust adapter.
3. Enforce architecture, semantic-version, sequence and security-epoch policy.
4. Write only the inactive slot and verify it against the manifest.
5. Persist PREPARED, then persist BOOT_PENDING (write-ahead intent).
6. Atomically arm the candidate through the boot-control adapter.
7. Confirm the running candidate only after boot-health checks.
8. Persist bounded failed-boot attempts and restore the previous slot at limit.

The callbacks are contracts, not fake implementations of cryptography, a
filesystem, a WAL or firmware control. Their production adapters must guarantee
durability and atomic boot selection. A failed or ambiguous operation must
fail closed and leave the transaction recoverable from the persisted record.

This core does not perform network access, shell execution, arbitrary file
extraction, firmware flashing or privileged host changes.
