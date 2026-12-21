# One-shot capability consumption

dak_capability_consume() is a convenience entry point for bounded one-shot
resource use. It verifies that actual_bytes does not exceed reserved_bytes,
then delegates to the existing reserve and commit ticket protocol.

The ticket sequence is consumed when the reservation is accepted. If a later
state transition invalidates the ticket, the operation may fail after sequence
advancement; the capability API intentionally does not permit replay. Long-lived
or asynchronous work must continue to use reserve(), commit() and abort()
directly so the caller retains explicit ticket ownership.

This helper does not weaken principal checks, resource identity/generation,
rights, range scope, expiry, byte/operation quotas or reservation table limits.
