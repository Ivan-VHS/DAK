# Infernal Foundations v1 — DAK Design

Date: 2026-12-13  
Owner: Ivan-VHS/DAK  
Status: staged native implementation; no hardware write path is included

## Ownership

DAK owns OS-specific native service implementations. Reaper owns portable language semantics and policy. Pytyliki remains the owner of bounded host mechanisms and processor-specific access. This increment adds only DAK service boundaries and host-testable C11 implementations; it does not migrate policy or generic hardware probing into this repository.

## Selected architecture

- Phantom Mesh adds bounded LWW-register and PN-counter merge functions. RMSP v1 remains the transport/session protocol. Durable journals, QUIC, peer authentication, snapshots and a complete CRDT catalogue are outside this native slice.
- Crypto Fabric adds a domain-separated SHA-256 object ID and an attestation pipeline. Trust lookup and asymmetric signature verification are injected callbacks; absent providers fail closed. No key material is stored by the new module.
- Splinter adds a caller-owned fixed-capacity debt ledger, direct dependency gates and evidence-gated resolution. It does not kill services or inject production faults.
- Power Governor consumes supplied fixed-point telemetry and emits advisory scheduler states. It does not probe sensors, write PMIC registers or change voltage, clock or priority.

## Design alternatives

A monolithic privileged daemon would combine unrelated lifecycles and imply unavailable transports, storage and hardware permissions. A docs-only plan would create no executable invariants. The selected split uses small C11 leaf libraries with no heap allocation and typed failures. Reaper policy mirrors remain separate language contracts.

## Safety invariants

1. Merge functions are deterministic, bounded and idempotent for valid inputs; divergent equal-version values fail explicitly.
2. Object identity is computed from a domain-separated digest; signature verification always requires a trusted-key callback and a real verifier callback.
3. Splinter resolution requires tests, a regression test, an updated contract and an evidence digest.
4. The power policy treats missing telemetry as unknown and never exposes a register-write API.
5. No new native module is linked into the freestanding Stage 1 kernel in this increment.

## Not claimed

This is not a full offline cloud stack, durable mesh service, encrypted vault, ZK build attestation, production fault-injection daemon, thermal map scheduler, voltage scheduler or hardware power-gating implementation. These require separately selected providers and target-specific qualification.
