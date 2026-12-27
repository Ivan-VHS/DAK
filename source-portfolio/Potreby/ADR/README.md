# Architecture Decision Records

ADRs record the constraint, decision and engineering cost at the time of writing. They do not replace source-level tests or the product canon. A decision may be accepted for a technical boundary while its implementation remains incomplete.

| ID | Decision | Status |
|---|---|---|
| [0001](0001-integer-simulation-clock.md) | Integer simulation clock at 60 Hz | Accepted |
| [0002](0002-reaper-combat-boundary.md) | Reaper combat boundary and deterministic update order | Proposed; product-canon reconciliation required |
| [0003](0003-data-driven-move-tables.md) | Move tables outside solver logic; integer-only balance arithmetic | Accepted |
| [0004](0004-input-replay-checksums.md) | Input-sequence replay with post-step checksums | Accepted as format/API contract |
| [0005](0005-layered-stage-profiles.md) | Layered stage profiles with fixed-point parallax | Accepted as data contract |

## Record format

Each ADR includes:

1. Context — the pressure or ambiguity that forced a decision.
2. Decision — the chosen rule and its explicit scope.
3. Consequences — benefits, constraints and follow-up obligations.
4. Implementation status — what exists, what is only a contract, and what has not been verified.

Do not rewrite an accepted ADR to hide an old trade-off. Supersede it with a new numbered record and link both directions.
