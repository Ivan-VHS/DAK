# Potreby ↔ HopeYouRise combat policy adapter

This file documents the CPU decision-policy adapter only. The full HopeYouRise
engine stack (HYR world runtime, fixed-step clock, generation-checked entities,
AABB broad phase, canonical state hash, software renderer, sprite-atlas renderer
and tick-driven animation clips) is documented in
[HopeYouRise engine integration](HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md).

The pinned upstream C17 combat policy is exposed through `potreby/hyr_ai.h`.
It provides the Aggressor, Duelist and Breaker decision profiles, Q16.16
distance evaluation, threat-telegraph response, recovery punishes and anti-repeat
memory.

Potreby remains authoritative for combat state, hitboxes, damage, stun,
hitstop, rounds and replay records. HYR AABB pairs are candidate/debug
information only and never authorize contact or damage. AI actions enter through
the existing bounded Potreby input queue.

The action mapping is deliberately conservative: Dodge is ordinary movement
without invulnerability, Slide is disabled, Feint is a no-op, Block uses Guard,
and Ability maps to the existing Special move. The adapter adds no stamina
meter, server, matchmaking or online feature.

See the [versioned adapter profile](../data/hope-you-rise-adapter.v1.json).
