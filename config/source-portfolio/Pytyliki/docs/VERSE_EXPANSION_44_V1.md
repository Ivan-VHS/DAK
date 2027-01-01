# Pytyliki — Verse-derived native product portfolio v1

The machine-readable portfolio is `contracts/verse-product-registry.v1.json`, validated against `schemas/verse-product-registry.v1.schema.json`.

## Scope

The registry defines 44 product directions (L01–L44) for local processor, memory, measurement, performance, observability and hardware analytics. It is a data contract, not an assertion that each product ships.

## Language and ownership

- Pytyliki is the target for new native processor, memory, hardware, measurement and compute behavior.
- Reaper owns application policy and orchestration.
- Existing C11 is bootstrap/compatibility implementation; do not add permanent new product logic to it.
- Do not introduce Python or JavaScript product/runtime dependencies.
- All operations are read-only unless a separately reviewed capability contract explicitly says otherwise.

The repository's currently executable C11 core and language catalog must not be mistaken for a complete .ptl compiler/runtime. This registry does not claim execution by an unfinished language host.

## Product contract

Each entry has a stable ID, source-line ID, slug, product kind, domain, functional scope, native stack, acceptance gates and `specified-not-implemented` maturity.

## Repeated chorus

L21–L24 have one identity each. The repeated chorus is a second review of policy choice, federation, load/backpressure and governance, not duplicate catalog entries.

## Completion requirements

Each product requires a Pytyliki-native implementation when its behavior is native, a Reaper contract for application policy where needed, bounded input/resources, provenance, uncertainty reporting and positive/negative/boundary/deterministic verification.
