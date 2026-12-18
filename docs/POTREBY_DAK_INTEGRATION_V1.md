# Potreby — Duck OS integration v1

## Canonical product

Potreby is the single first-party fighting-game product in Duck OS. Earlier fighting-game projects and experiments are migration sources only; they are not parallel products. Their legacy names, screenshots and assets do not become runtime content automatically.

## Runtime ownership

- **Reaper** owns action admission, command-policy validation and CPU intent.
- **DAK C17** owns deterministic combat resolution and the bounded combat state.
- **dak_game_engine** owns the shared world, entity handles, Q16.16 transforms and fixed-step clock.
- **Mora** owns catalogue discovery and the user-facing application panel.
- **Pytyliki/device broker** remains the future owner of privileged hardware and process mechanisms. Potreby requests no capabilities.

Potreby does not introduce a duplicate ECS, second world clock, second scheduler or direct kernel/device access.

## Included vertical slice

- Eight original identities and archetypes: Arven, Neris, Mael, Droma, Siven, Orna, Rauk and Tessa.
- Light, heavy and special move data with startup, recovery, resource cost, damage and Q16.16 range.
- Guard, stamina regeneration, combo scaling, repeated-action heat reduction and hitstun.
- Simultaneous contact evaluation before health changes.
- First-to-two rounds and 99-second round clock at 60 simulation ticks per second.
- ABI, world-generation, stale-entity, action-bound and monotonic-tick validation.
- Reaper policy for action admission and bounded CPU decisions.
- Mora app definition and Game catalogue registration.

## Explicit limits

The application manifest keeps native process launch disabled. The native game-session broker, renderer/compositor adapter, production assets, audio device backend, save/replay service, controllers and online service are not implemented by this integration. The Mora panel is discovery/information only; it does not pretend to launch a game window.

## Build and tests

The C17 target `dak_potreby_combat` links to the shared `dak_game_engine`. CTest target `dak-potreby-combat-core` covers roster, move timing, guard, range, tick sequence, stale handles and round progression. Reaper policy tests live in `policy/tests/potreby_game_policy_v1.rpr`; their runtime result must be recorded from the repository's real Reaper test runner, not inferred from the file existing.

## Originality and provenance

All fighter names and combat data in this slice are original to Potreby. No third-party character art, logos, maps, music, animation or source assets are bundled. Future visual/audio assets must have recorded authorship or an explicit compatible licence and provenance. Older Pondl/Ponble artefacts remain archived for migration research; they are not automatically imported into the release.
