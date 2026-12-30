# Potreby ecosystem integration notes v1

This is a contract map, not a code-copy manifest. Each repository contributes only the boundary that matches its responsibility.

| Repository | Applied engineering contract | Deliberately not imported |
|---|---|---|
| Reaper | Canonical deterministic 60 Hz simulation, move timing, AI and replay source | Native C++ simulation is not substituted for Reaper runtime semantics |
| DAK | Q16.16 / integer world model, bounded event queue, host-owned audio asset IDs | Potreby does not invent DAK asset IDs or synthesize PCM inside the combat runtime |
| VentuSample | Offline deterministic procedural impact synthesis, float headroom, signal-integrity reporting | No audio device, DAW callback or audio-production module is added to Potreby |
| SAM | P95/P99 frame-budget measurement and seed comparability as performance acceptance concepts | SAM's .NET frame contracts are not linked into the Reaper VM |
| Kaskad | Explicit version/seed/state requirements for reproducible signal transforms | No claim of physical energy conservation is inferred from a signal metric |
| Kungen | Observable structure, timing, coordination, distance, protection and recovery criteria | No real-world fighting instruction or unsafe contact mechanics are moved into the game engine |
| Pytyliki | Release provenance, bounded archives, per-file SHA-256 and target-platform honesty | No cross-platform artifact relabelling or unsupported native runtime packaging |
| OPlague | Validate-before-publish, fail-closed bounds, explicit evidence and no destructive overwrite | No driver-management code or hardware privilege path is added to Potreby |

## Integration boundary

Potreby calculates logical hit results and emits a versioned feedback record. The host maps the logical waveform profile to a VentuSample asset or generation request and owns playback. VentuSample's new impact bus is offline-only; it is not a real-time audio callback and does not open a device. DAK host integration may later map the event to `dak_game_audio_emit` after the host resolves an actual registered `asset_id`.

## Verification boundary

The Reaper reference workflow is the authority for `.rpr` parsing and runtime tests. The CMake CI verifies the native presentation host, authoritative JSON data, package structure and release manifest. DAK compilation remains a separate contract until the DAK headers/library are pinned and built in CI. Do not mark the DAK adapter or Reaper runtime as locally verified without those toolchain runs.
