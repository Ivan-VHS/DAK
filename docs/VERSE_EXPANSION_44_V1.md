# DAK — Verse-derived system product portfolio v1

This document records the 44 line-derived system product directions in `applications/verse_product_registry.rpr`.

## Scope

The registry contains one proposed DAK product per unique source line (L01–L44). It is an architectural portfolio, not 44 shipped applications and not a change to the existing 45-identity DAK application admission catalog.

The registry status `specified-not-implemented` is deliberate. A product becomes implemented only after its own Reaper domain logic or Pytyliki native mechanism exists, has a versioned contract, and passes focused tests.

## Language ownership

- Reaper owns application behavior, policy, service contracts, orchestration and user-space application logic.
- Pytyliki owns native system, processor, memory, device and hardware-facing mechanisms.
- Do not add new Python, C/C++, Rust, JavaScript, TypeScript, shell or other permanent executable product logic.
- The current C/C++ kernel path and Python/JavaScript tools remain bootstrap or compatibility material; do not extend them for new product features.
- Registry admission is not execution permission and never grants a kernel capability.

## Product contract

Rows expose stable product ID, source line, slug, name, kind, source concept, native stack and maturity. The Reaper module provides lookup, source-line selection and catalog integrity checks.

## Repeated chorus

L21–L24 remain four unique products. The repeated chorus is a second policy/federation/stability/governance evolution and verification pass, not four extra product identities.

## Acceptance gate for each product

1. Domain and threat model.
2. Versioned Reaper/Pytyliki contract.
3. Explicit capability and resource boundary.
4. Implementation in the owning native language.
5. Positive, negative, boundary and deterministic tests.
6. Evidence and documentation.

## Current status

- Portfolio entries: 44.
- Registry source: `applications/verse_product_registry.rpr`.
- Product backend implementations: not claimed.
- Kernel execution, host side effects and hardware access: not provided by this registry.
