# ADR-0003: Data-driven move tables and integer-only balance arithmetic

- Status: Accepted
- Date: 2026-12-24
- Scope: Reaper fighter and move definitions

## Context

When move startup, active duration, recovery, damage, range and resource costs are embedded in resolver branches, the solver becomes a hidden content database. Balance edits then risk changing control flow. Floating-point multipliers also make the exact damage rounding rule less visible.

## Decision

Move definitions are stored in explicit tables in the data module. Shared light/heavy/special templates are separate from named fighter-specific overrides. The resolver selects a row and applies a documented integer formula:

damage = base_damage + (fighter_power × power_num) // power_den

The denominator is a positive integer. Timing, range, stamina, meter, hitstun and blockstun remain integer data. Fighter names and signature labels are retrieved from fighter data rather than synthesized by the solver.

## Consequences

Positive:
- Content review can compare move rows without reading state-machine branches.
- The rounding rule is deterministic and reviewable.
- A fighter-specific exception is visible as a data override.

Cost:
- The table schema is positional and therefore needs comments, tests and version discipline.
- New fields require an intentional schema update and validation.
- Balance values remain test baselines until playtested; the ADR does not certify tournament balance.

## Implementation status

potreby_data.rpr now separates move_templates() and special_move_overrides() from move_definition(). Damage multipliers use integer numerator/denominator arithmetic. The acceptance test checks representative integer damage values and named special moves. Reaper execution remains pending.
