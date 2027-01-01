# Potreby Combo Arena — Reaper semantic source

The HTML combat prototype is mapped to the Reaper native UI scene contract. The scene gives stable IDs to the arena, fighters, health/status metrics, combat history and seven action controls.

Combat commands are explicit: `combat.attack`, `combat.feint`, `combat.block`, `combat.undo_step`, `combat.clear_round`, `combat.start_round` and `combat.next_fight`. Reaper declares the action intent; the game runtime remains responsible for state transitions and validation.

**Compatibility boundary:** the original HTML remains available until the Reaper UI renderer and game event adapter pass interaction and visual parity checks.
