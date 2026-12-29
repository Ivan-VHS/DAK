# Pytyliki — ADP repository boundary

**Canonical domain:** bounded native systems mechanisms and reproducible processor/host measurements.

## Owns
- Processor/ISA/SIMD facts, memory/ABI primitives and bounded native host mechanisms.
- Reproducible CPU, memory and numerical measurement workloads and their evidence envelopes.
- Pytyliki's own language and partial language surfaces, only at their documented maturity.

## Does not own
- Device inventory, driver-package inspection, signature evidence or driver safety verdicts (OPlague).
- OS boot, kernel, device lifecycle or desktop/session behavior (Duck OS).
- Audio DSP, sample generation, chopping, arrangement or audio routing (VentuSample).
- General-purpose language semantics and cross-project policy (Reaper).
- The meaning or truth status of mathematical claims (Kaskad).

## Permitted collaboration
- Consume Reaper language/policy contracts.
- Supply Duck OS, OPlague or VentuSample with generic bounded native primitives only through a named versioned ABI/library contract and parity evidence.
- Share measurements as immutable evidence with source revision, target, options and reproducibility metadata.

## Prohibitions
- Do not implement a second device/driver evidence workbench.
- Do not turn a measurement or capability report into an unsupported hardware-control claim.
- Do not retain audio-domain modules.
- Do not copy peer modules or generic ecosystem directories without a local owner and consumer.

**Default:** no cross-repository dependency unless it appears in the canonical ADP registry and is pinned locally.

Canonical policy: https://github.com/Ivan-VHS/Reaper/blob/main/docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md
