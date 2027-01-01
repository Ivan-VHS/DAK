# Potreby 0.4.0 — runtime architecture

## Product build boundary

The repository root CMake project builds one active native game target from `02-Current-Source/v0.4.0/`. That target is a C++20 / Linux / X11 application. The root `src/` deterministic combat/replay library, the Reaper scripts, and DAK integration materials are retained engineering references; they are not additional shipped game runtimes.

```text
Potreby host (source/main.cpp)
  ├─ menus, selection, locked eight-cell plans
  ├─ keyboard mapping: P1 Z/X/C, P2 N/M/comma
  ├─ procedural simulation adapter
  │    └─ ProceduralCombat (source/procedural_combat.cpp)
  ├─ HUD, fighter presentation, event log
  └─ profile and match-result persistence

ProceduralCombat
  ├─ 60 Hz fixed-step accumulator
  ├─ seeded deterministic PRNG
  ├─ 8 locked cells × 3 actions
  ├─ 5–15 second cell windows
  ├─ 15 procedural phases per cell
  ├─ fighter motion, startup/active/recovery
  ├─ AABB hitbox/hurtbox contact
  ├─ guard, hitstun, knockback and pushboxes
  └─ ordered combat event stream
```

## Planning and actions

Each player supplies exactly eight actions. The action vocabulary is deliberately small:

- `Hand` — close-range attack.
- `Foot` — longer-range attack with different startup, recovery and knockback.
- `Guard` — defense, spacing and evasive behavior.

The CPU builds its own eight-cell plan for single-player modes. The native host maps keyboard presses into the `CombatAction` enum before starting the simulation. Input is locked for the duration of the round; live motion-command buffering and gamepad remapping are not implemented in this host.

## Authoritative simulation

`ProceduralCombat` advances at 60 logical ticks per second independently of the X11 render cadence. `advance()` carries fractional ticks and now ignores non-finite or negative elapsed time and caps one call to 250 ms (15 fixed ticks) to prevent an unbounded catch-up after a stalled window. Tests can call `step_ticks()` directly to reproduce exact simulation steps.

The round is deterministic for identical fighter definitions, plans and seed. A xorshift32 generator selects each cell duration inside the configured 5–15 second window and selects per-procedure tactical variations. A change to this generator changes replay determinism and must be treated as a simulation-contract change.

Each of eight cells runs fifteen procedure phases. Each procedure may alter the tactical variation used by the two fighters. Neighboring previous/current/next cell actions can arm named combo modifiers. A combo does not bypass collision: a hit still requires a valid active attack window and actual hitbox/hurtbox overlap.

## Fighter state and collision

Each fighter has a shared runtime structure with health, arena position, facing, jump height, attack phase, stun timer and current motion. The engine updates both fighters, resolves pushbox separation, recalculates facing, gathers both players' contacts, then applies the gathered contacts. Gathering both contacts first permits simultaneous trades.

Hitbox and hurtbox rectangles are separate. Hand and Foot use different reach and vertical bands. Guard blocks only when the defender is facing the attacker. A successful hit applies bounded health loss, hitstun, knockback and wall-splat scaling. The `hit_applied` flag prevents one active attack from damaging the opponent on every active tick.

The current procedural runtime implements short hit-stop windows on confirmed hit, block and counter contacts. The global tick and cell timer continue while fighter motion/attack frames freeze. A formal transition-table FSM, external data-driven frame tables, debug hitbox rendering, input buffering and rollback networking remain follow-up tasks. Attack frame values remain internal constants.

## Host, assets and persistence

The X11 host owns menus, keyboard events, portraits, HUD and presentation effects. It consumes immutable state snapshots and the combat event stream; it does not decide whether a strike connects. The portrait atlas loader has a monogram fallback. The build does not redistribute historical art until per-asset rights have been verified.

The host stores player profile and a last-match summary under the user's XDG data directory (or `~/.local/share/potreby`). Full deterministic replay-file persistence is not yet wired into this runtime. There is no online PvP or rollback claim.

Potreby intentionally has no audio-production subsystem. Archived audio provenance metadata does not mean that audio assets are built or redistributed.

## Legacy compatibility debt

`source/main.cpp` still contains the older tactical resolver helpers because the CLI self-test retains regression checks for those historical rules. The live Fight screen calls `ProceduralCombat`, not that resolver. Removing or relocating the legacy helpers is still required to reach a single-rule-engine source layout; it is not silently described as complete.

## Build and verification

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby --self-test
```

The native executable requires X11 for the interactive window. The procedural combat test target is headless and covers action validation, cell/procedure counts, time windows, collision, blocking, combos, trades, deterministic seeds, bounded elapsed-time handling, and one hundred seeded headless rounds. CI results remain the authoritative build gate for a proposed merge.
