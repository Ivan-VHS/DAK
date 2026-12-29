# Potreby C# presentation contracts migration receipt v1

**Status:** PARTIAL — record/enum contracts and visual profile validation are represented in Reaper.
**Target:** `reaper/presentation_contracts.rpr`
**Compatibility source retained:** `csharp/Contracts.cs`
**Related C# runtime retained:** `csharp/PresentationRuntime.cs`
**Host boundary retained:** `csharp/HostAdapter.cs`

## Ported

- ImpactKind, HitZone, SurfaceMaterial, AnimationCueFlags, VfxKind, CameraEffectKind and AudioLayerKind membership sets.
- Exact integer ABI bounds for identifiers, coordinates, normals, impulse/speed, combo index, hit-stop and cue values.
- Match/event identity, distinct fighter slots, nonzero contact normal, valid enum values and the 30-frame native hit-stop ceiling.
- VFX, camera, audio, haptic and persistent fighter visual-state shape/value validation.
- Default visual profile, 64..8192 source-texture edge, mandatory pixel-grid/nearest-sampling, and rejection of unsupported ray tracing/path tracing/Nanite requests.

## Not yet ported

The C# presentation runtime still performs match lifecycle, event-sequence/tick ordering, severity calculation, cue construction, deterministic per-effect seed derivation, VFX/camera/audio selection, haptics and persistent fighter visual state transitions. The host adapter still submits the resulting cue to the presentation sink. This PR ports the value contracts, not the runtime algorithm.

## Host and parity boundary

Renderer/audio/input/haptics submission remains native/host work. The source records are mapped to Reaper maps and lists. Reaper currently groups integers and floats under `kind(number)`; all numeric values are checked for integrality and ABI bounds, but the original C# exact integer primitive distinction requires ABI-level typed input.

## Retirement gate

Keep C# Contracts and PresentationRuntime until all runtime algorithms are ported, the Reaper fixture runs in CI, differential C# vs Reaper outputs match across every enum/edge case and deterministic seed, and the existing host adapter consumes the Reaper record contract without changing confirmed-combat authority.
