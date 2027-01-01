# VentuSample source decomposition v1

**Status:** eight source responsibilities extracted into independent static libraries.  
**Scope:** offline DSP, evidence serialization, optional Reaper integration, stochastic routing and generator core.

## 1. Independent libraries

| CMake target | Ownership | Dependency |
|---|---|---|
| `ventusample_pytyliki_dsp` | C11 offline DSP compatibility primitives | leaf |
| `ventusample_stochastic_router` | seeded offline routing | shared audio value types only |
| `ventusample_audio_evidence` | signal-evidence validation and canonical JSON | leaf; core retains a transitive compatibility link |
| `ventusample_reaper_bridge` | optional Reaper ABI adapter | links `reaper_ffi` only when `REAPER_SOURCE_DIR` is explicitly set |
| `ventusample_occasion_planner` | pure bounded arrangement/allocation planning | no generator implementation dependency |
| `ventusample_atomic_quantum` | bounded state-vector operations | standard C++ only; no audio buffer or generator dependency |
| `ventusample_careguard` | pure safety/guard policy decisions | no Qt or generator dependency |
| `ventusample_audio_telemetry` | atomic callback/render observations | no renderer or desktop implementation dependency |
| `ventusample_core` | generator, genre, plugin lifecycle, quantum audio, mastering, transactions and telemetry | DSP + router + audio evidence |
| `VentuSample` | optional Qt desktop | core + Reaper bridge + Qt |

## 2. Changes in the first increment

- `audio_evidence.cpp` is no longer compiled into `ventusample_core`; it is compiled once into `ventusample_audio_evidence`. The evidence test links that library rather than compiling a duplicate source copy.
- `reaper_expression.cpp` is no longer compiled into the DSP/generator core. It is compiled into `ventusample_reaper_bridge`.
- The optional Reaper FFI link and `VENTU_HAS_REAPER` compile definition are scoped to the bridge target. Desktop and bridge tests link it explicitly. The default core can now build without discovering or linking the Reaper runtime.
- Existing target names and audio formats remain unchanged; the core keeps a transitive audio-evidence dependency for compatibility with prior consumers.

## 3. Architectural invariants

The renderer stays offline and scalar C++20. The Reaper adapter remains opt-in, versioned and non-authoritative for audio execution. Qt does not enter DSP/evidence libraries. No real-time callback, physical audio-device access, live plugin hot-swap or full DAW host is introduced by this refactor.

## 4. Verification gates

Check the default no-Reaper configuration and the explicit Reaper-enabled configuration separately. Run the audio-evidence tests, stochastic-router tests, generator/genre/plugin/quantum/mastering tests, bridge tests, full CTest and supported Qt builds. Compare output manifests, audio buffers, numeric precision and deterministic seed behavior before and after each extraction.

## 3. Changes in the second increment

- Extract occasion planning, atomic-quantum operations, careguard decisions and audio telemetry into their own static libraries.
- Move each focused test to the corresponding owning target.
- Keep `ventusample_core` as a PUBLIC aggregate for current applications.
- Keep preset store, audio diagnostics and plugin manager in core until their dependencies on generator parameter values, AudioBuffer and built-in registration are explicitly inverted.

## 4. Architectural invariants

The renderer stays offline and scalar C++20. The Reaper adapter remains opt-in, versioned and non-authoritative for audio execution. Qt does not enter DSP/evidence/domain libraries. No real-time callback, physical audio-device access, live plugin hot-swap or full DAW host is introduced by this refactor.

## 5. Verification gates

Check the default no-Reaper configuration and the explicit Reaper-enabled configuration separately. Run audio-evidence, stochastic-router, occasion, atomic-quantum, careguard, telemetry, generator/genre/plugin/quantum/mastering tests, bridge tests, full CTest and supported Qt builds. Compare output manifests, audio buffers, numeric precision and deterministic seed behavior before and after each extraction.

**The increment separates eight source responsibilities beyond the aggregate core, but it does not claim a full split of `ventusample_core` or a real-time audio engine.**
