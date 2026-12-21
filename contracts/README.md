# DAK versioned contracts

This directory is the canonical registry for cross-boundary DAK contracts. JSON Schema definitions and fixtures live in schemas/ and contracts/examples/; executable policy remains Reaper, and privileged mechanisms remain Pytyliki.

- Registry: game-first.v1.json
- Architecture and ownership: docs/DAK_GAME_FIRST_BACKEND_V1.md
- Contract status: draft until schema fixtures and Reaper conformance pass in CI.
- kernel-enforced requires independent native-provider evidence; passing a policy test is not proof of a context switch, DMA operation, GPU submission or cryptographic attestation.

Contract records define ownership, versions, units, bounds, error behavior and ABI compatibility. They do not duplicate domain logic.
