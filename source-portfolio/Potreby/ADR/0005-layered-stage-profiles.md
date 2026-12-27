# ADR-0005: Layered stage profiles with fixed-point parallax

- Status: Accepted as data contract
- Date: 2026-12-24
- Scope: Stage composition metadata

## Context

A stage needs readable depth without making gameplay coordinates depend on decorative art. Hard-coding parallax and layer order in renderer code makes stage variants difficult to inspect and can cause background motion to leak into hit detection.

## Decision

A stage profile is an ordered list of independent visual layers. Each layer records an asset key, depth order, horizontal and vertical Q16 parallax multipliers, U16 opacity and a small blend-mode identifier. The scene profiles introduced here are Helios and Industar.

The combat plane remains the reference plane. Parallax offsets are presentation-only integer transforms and must never alter fighter positions, collision range or replay state. Asset keys are stable contracts; they do not assert that final images or a complete renderer are present.

## Consequences

Positive:
- Scene composition is inspectable as data.
- Fixed-point parallax is portable and avoids floating-point camera math in the metadata path.
- A future renderer can consume the same schema across host platforms.

Cost:
- The renderer must validate asset lookup, blend support and layer ordering.
- More layers increase draw work and content review burden.
- Helios/Industar art production and visual regression capture remain separate tasks.

## Implementation status

potreby_scene.rpr adds two ordered six-layer profiles, Q16 offset calculation and range/order validation. No final Helios/Industar assets or renderer integration are claimed.
