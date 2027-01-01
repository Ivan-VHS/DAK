# Potreby roadmap 0.6.0

## Delivered in 0.6.0 source

- Eight tactical cells, each with three explicit choices: Attack, Maneuver, Mobile Guard.
- Live frame-loop footwork and spacing: fighters approach, retreat, angle out and respond during the round instead of waiting motionless between actions.
- Range-aware hit resolution, whiff handling, threat-based evasion, counter windows and mobile guard.
- Adaptive CPU reads repeated attacks/guards, player movement, spacing, fighter speed and health; higher difficulty reacts more deeply.
- Meter is earned by pressure, defense and evasion and enables fighter-specific signatures.
- Dynamic attack/evasion/guard pose overlays and continued arena effects.
- Reaper standalone AI and engine improvements for adaptive movement during attack and guard.
- Native self-test coverage extended for action mapping, movement and opponent adaptation.

## Next engineering gates

1. Add a versioned adapter that makes Reaper's deterministic 60 Hz state authoritative for the native X11 host; test input, pause, hitstop, action timing and frame pacing end-to-end.
2. Connect immutable animation clips and draw packets to the actual host render loop; implement GPU backend, bounded texture streaming and real full-body fighter clips.
3. Add visual regression for every fighter/action/arena, and measure p50/p95/p99 frame time and GPU time on supported systems.
4. Replace remaining dynamic allocation in combat hot paths with caller-owned arenas/fixed pools; instrument allocation counts per logical simulation tick.
5. Add caller-owned replay buffers, snapshot/restore and corrected-input rollback; compare deterministic state digests over seeded soak rounds.
6. Build and verify the Reaper/MOST compiler pipeline and bytecode path; do not interpret source strings during combat.
7. Wire Duck shell app manifest, file associations and atomic update/rollback through the actual host/updater interface.

Release claims require executable evidence for each gate. A documented API, a source change or a queued CI run alone is not proof of completed runtime integration.
