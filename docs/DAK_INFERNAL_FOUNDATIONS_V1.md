# DAK Infernal Foundations v1

Status: bounded host-testable C11 implementation slice.

## Phantom Mesh

- Native: foundation/phantom_mesh.c — deterministic LWW register and PN-counter merge with fixed replica limits.
- Policy: policy/specs/network/phantom_mesh.rpr — local-fresh / local-stale / remote / declared analogue / unavailable selection and bounded prefetch admission.
- Transport: existing RMSP v1 remains authoritative. This native module is not a QUIC client, durable queue or general CRDT library.

## Crypto Fabric

- Native: foundation/crypto_fabric.c — SHA-256, domain-separated DAK-CAS-v1 object IDs, constant-time digest comparison, trusted-key and signature-provider callbacks.
- Policy: policy/specs/storage/crypto_fabric.rpr — consumes provider outcomes only.
- Signature algorithms and protected key storage remain provider-owned. A missing provider returns unavailable. This is not an encrypted filesystem, Vault replacement or ZK proof system. SHA-256 is the v1 digest; BLAKE3/SHA3 requires version negotiation and cross-platform vectors.

## Splinter

- Native: foundation/splinter.c — fixed-capacity caller-owned ledger, module/dependency gates, global critical-debt deploy gate and evidence-gated resolution.
- Policy: policy/specs/services/splinter.rpr — deterministic gate and proof requirements.
- No production fault injection or automatic service disruption is implemented. Fault experiments require a separately isolated, explicit test harness.

## Power Governor

- Native: foundation/power_governor.c — fixed-point telemetry-to-advisory-mode mapping.
- Policy: policy/specs/system/power_governor.rpr — same conservative decision intent.
- No device probing, voltage scheduling, PMIC writes, body-bias, clock gating or frequency changes are implemented. The module is not linked into the freestanding Stage 1 kernel.

## Verification

The CMake target dak_infernal_foundations_tests exercises CRDT replay/conflict/overflow, SHA-256 known-answer and attestation paths, Splinter resolution evidence and power-telemetry boundaries. The native policy test source is tests/reaper/infernal_foundations_tests.rpr; it must be run by the selected Reaper contract runner.
