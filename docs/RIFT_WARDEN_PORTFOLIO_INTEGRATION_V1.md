# Rift Warden — portfolio integration map v1

**Canonical game:** DAK / Illidia  
**Implementation branch:** `feat/rift-warden-expansion-2027`  
**Release posture:** qualification pending; the DAK catalog keeps `launchable: false`.

This work uses all 13 currently accessible repositories. Each repository has a concrete, role-specific artifact. DAK owns and executes the game; other repositories contribute adapters, tools, contracts or production evidence without creating competing sources of truth.

## Ownership and interfaces

| Repository | Contribution | Ownership boundary | Evidence artifact |
|---|---|---|---|
| **DAK** | C11 60 Hz simulation, Qt native host, three evolving Warden masks/arenas, deterministic telegraph, tests, Illidia launcher, build and catalog wiring | Sole authority for combat state, input, timing, outcome and installed game | `src/arcade1b_fusion.c`, `src/projects/arcade1b-dx/native/fused_game_host.cpp`, `tests/test_arcade1b_fusion.c` |
| **HopeYouRise** | Engine snapshot/render/replay bridge contract | Optional engine consumer; no second combat simulation | `docs/RIFT_WARDEN_ENGINE_BRIDGE_V1.md` |
| **Potreby** | Cross-game replay/event interoperability boundary | Potreby remains its own tactical eight-cell fighting game | `docs/RIFT_WARDEN_INTEROPERABILITY_V1.md` |
| **Reaper** | Typed-rule and conformance-vector contract for a future Reaper-authoritative module | No Reaper runtime is allowed to co-advance the DAK state until parity is proven | `docs/RIFT_WARDEN_TYPED_RULES_CONTRACT_V1.md` |
| **VentuSample** | Event-to-audio cue mapping, bus and realtime constraints | Audio is asynchronous presentation; audio must never block or mutate simulation | `docs/RIFT_WARDEN_AUDIO_CUES_V1.md` |
| **DIND** | Cinematic storyboard and shot/tick handoff | Film timeline is 24 fps; game simulation remains 60 Hz | `docs/RIFT_WARDEN_STORYBOARD_V1.md` |
| **Noi** | Look-development and material/color grade profile for the three mask forms | Profile only; no existing LUT or calibrated runtime capture is overwritten | `docs/RIFT_WARDEN_LOOKDEV_PROFILE_V1.md` |
| **Builder-UPT** | Reproducible configure/build/test plan | Declared target is experimental until executed and artifact hashes are recorded | `config/projects/rift-warden.v1.json` |
| **SAM** | Fail-closed release and merge evidence gates | No auto-merge, branch-protection bypass or qualification-by-document | `docs/RIFT_WARDEN_RELEASE_GATE_V1.md` |
| **Pytyliki** | Bounded performance workload and evidence schema | Budgets are targets, not measured benchmarks or host tuning instructions | `docs/RIFT_WARDEN_PERFORMANCE_PROFILE_V1.md` |
| **OPlague** | Read-only package/runtime compatibility inspection matrix | No driver install, firmware write or privileged host change | `docs/RIFT_WARDEN_PACKAGE_COMPATIBILITY_V1.md` |
| **Kaskad** | Exact finite timing arithmetic and reproducible invariants | Timing analysis is not a balance proof or predicted win rate | `docs/RIFT_WARDEN_FINITE_TIMING_MODEL_V1.md` |
| **Kungen** | Fictional character-animation timing/readability reference | No change to Kungen's martial-arts curriculum or real-world instruction | `docs/RIFT_WARDEN_ANIMATION_REFERENCE_V1.md` |

## Deterministic combat constants

- Simulation: 60 ticks/s.
- Beat pulse period: 48 ticks.
- Warden counterattack period: 36 ticks.
- Vulnerability phase period: 96 ticks.
- Six successful beat/phase/orbit-aligned strikes break the six seals.
- Full orbital turn: 65,536 Q16 units.
- Boss hit angular tolerance: 2,600 units; counterattack tolerance: 1,800 units.

The host warning reads the same 36-tick constant as the C11 simulation. Presentation timing must not introduce another attack schedule.

## DAK implementation path

The desktop CMake project includes the Arcade Fusion native project and emits both game hosts beside the desktop binary. Illidia resolves the canonical bundled executable and starts it through `QProcess` without a shell or privilege escalation. The catalog entry remains non-launchable until runtime, package, launcher and visual regression gates pass.

The game presents three consecutive visual masks within one encounter:
1. Hogfather — snowbound village, warm windows, butcher iron and forge amber.
2. Swamp Golem — drowned cemetery, roots, damp stone, fungi and rift violet.
3. Clockwork Executioner — mechanical castle courtyard, wet steel, gearwork and furnace amber.

These are presentation phases attached to the existing six-seal health state; they do not create additional bosses or change combat rules.

## Qualification status

The C11 core has a Windows CI run with a successful configure/build and 2/2 CTest tests. A prior quickgames run did not reach the game build because the pre-existing Qt installer workflow passed invalid arguments; this branch corrects those arguments and a new Qt-host run is queued/in progress. The full native desktop package, Qt smoke test, screenshots, and target-platform artifact inventory are not yet verified.

The existing .NET ABI job also has an independent repository mismatch: the configured .NET executable project contains Reaper `.rpr` sources and no C# entry point, so dotnet run reports CS5001. This is not evidence of a DAK C11 core failure and must be repaired at the Reaper/.NET contract boundary before the whole workflow can be called green.

## Pull requests

- [DAK #1310](https://github.com/Ivan-VHS/DAK/pull/1310)
- [HopeYouRise #52](https://github.com/Ivan-VHS/HopeYouRise/pull/52)
- [Potreby #221](https://github.com/Ivan-VHS/Potreby/pull/221)
- [Reaper #1537](https://github.com/Ivan-VHS/Reaper/pull/1537)
- [VentuSample #823](https://github.com/Ivan-VHS/VentuSample/pull/823)
- [DIND #179](https://github.com/Ivan-VHS/DIND/pull/179)
- [Noi #118](https://github.com/Ivan-VHS/Noi/pull/118)
- [Builder-UPT #111](https://github.com/Ivan-VHS/Builder-UPT/pull/111)
- [SAM #393](https://github.com/Ivan-VHS/SAM/pull/393)
- [Pytyliki #959](https://github.com/Ivan-VHS/Pytyliki/pull/959)
- [OPlague #794](https://github.com/Ivan-VHS/OPlague/pull/794)
- [Kaskad #680](https://github.com/Ivan-VHS/Kaskad/pull/680)
- [Kungen #375](https://github.com/Ivan-VHS/Kungen/pull/375)

All listed pull requests are review proposals, not completed merges.
