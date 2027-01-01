# Verified Runtime Commit v1

**Status:** implemented C11 bootstrap/runtime-compatibility slice; Pytyliki-language parity remains an explicit migration gate.

The existing runtime transaction API already stages bounded byte/schema changes and verifies its internal CRC. This extension adds `pl_rt_flash_verified`, which requires a caller-supplied semantic postcondition callback before committed bytes can be published.

## Contract

1. Check transaction state, expected generation, generation overflow and staged CRC.
2. Invoke the required validator with the immutable staged payload, its exact byte length and schema version.
3. On rejection, return `PL_RT_INTEGRITY` without changing committed bytes, staged bytes, generation or event history.
4. On acceptance, allocate the committed copy first, then atomically replace committed state and advance generation.

The validator must be deterministic and side-effect-free. It does not get a mutable transaction pointer. A missing validator is rejected.

## Migration boundary

This is a C11 compatibility/bootstrap API, not a claim that the Pytyliki language frontend/runtime is complete. The canonical Pytyliki implementation must reproduce the validator contract, schema semantics, failure behavior and generation rules before the C11 bridge can be retired. Parity requires the same positive, negative, boundary and failure-atomicity fixtures.

## Verification

The existing `runtime-transaction-contract-tests` CTest target now covers both rejected and accepted verified commits, including unchanged committed/staged state and generation after rejection.
