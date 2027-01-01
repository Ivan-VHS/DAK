# NEXT-10 — Procedural Instrument Forge

**Task:** Add deterministic C# instrument-authoring code and connect its recipes to VentuSample's native offline synthesis engine.  
**Branch:** `feat/procedural-instrument-forge-reference`  
**Owner:** VentuSample domain-integration engineering.

## Known / Inferred / Unknown

- **Known:** the production renderer is C++20; seeded offline rendering is the correctness authority; VST3 SDK integration is optional and currently not part of the configured build.
- **Known:** the host must not load arbitrary DLL/SO code, and its audio processing boundary must not perform file I/O, allocation or blocking work.
- **Inferred:** a bounded, offline C# authoring tool can generate versioned instrument recipes, while the native C++ engine remains responsible for loading, validating and rendering them.
- **Unknown:** whether a .NET 10 SDK and a Steinberg VST3 SDK are installed in the eventual build environment; neither is assumed.

## Rolling ten-stage horizon

| # | Outcome | Dependency / acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm repository routing, language and audio boundaries | Read AGENTS, language profile, VST3 platform contract and renderer entry points | Existing language ownership may constrain runtime placement; keep C# authoring-only | High | Verified |
| 2 | Define strict `.vti` v1 recipe format and bounds | Version header, exact field set, parser rejects unknown, duplicate, non-finite and out-of-range values | Malformed files must fail closed | High | Implemented; CI pending |
| 3 | Implement deterministic C# recipe generator | No external packages/network; same seed produces byte-identical recipes; bounded count and output writes | .NET SDK may be absent locally; add self-test and optional build integration | High | Implemented; CI pending |
| 4 | Implement native C++ recipe parser and procedural voice synthesizer | Bounded file parser; layered partial/body/exciter model; seeded voice variation; no callback I/O | Keep synth offline and avoid claiming VST3 hosting | High | Implemented; CI pending |
| 5 | Connect recipes to existing render path | Procedural timbre loads before melody rendering, uses a separate seed stream, legacy timbres retain their original dispatch path | Validate the recipe before allocation; empty render on invalid profile | High | Implemented; CI pending |
| 6 | Expose recipe selection in Qt UI and preset persistence | File chooser, settings round-trip, versioned preset field, useful invalid-file error | UI target is optional when Qt is absent | High | Implemented; CI pending |
| 7 | Add parser, synthesis, determinism and regression tests | Positive, malformed, boundary, alternate-seed, eight bundled recipes, end-to-end render and legacy preset tests | Cross-platform FP tolerance differs; assert exact same-build determinism | High | Implemented; CI pending |
| 8 | Add optional .NET self-test/build hook and run native test suite | Dedicated workflow installs .NET 10, builds the tool with warnings-as-errors, self-tests and compares two generated banks; CMake's generator target is optional | Toolchain availability in local environment is Unknown | Medium | Workflow added; CI pending |
| 9 | Reconcile VST3 delivery boundary | Document what is native-engine integrated vs. what still needs explicit Steinberg SDK and host tests | No SDK means no .vst3 binary; do not imply otherwise | High | Documented; VST3 remains separate |
| 10 | Review diff, refresh evidence, create PR | Commit and PR link; exact checks and limitations reported | Protected branch or CI may block merge | High | In progress |

## Acceptance scope

**Implemented in this branch:** C# deterministic instrument-recipe authoring, versioned data contract, native C++ offline procedural instrument renderer, pack-manifest provenance, integration into Ventu's existing render API and desktop selection/preset flow. Build and test execution remain pending CI evidence.

**Not claimed by this task:** managed C# execution inside the audio engine, arbitrary managed/native plug-in loading, real-time VST3 hosting, a built or host-certified `.vst3` bundle. Those require the separately governed VST3 adapter and SDK build gates.
