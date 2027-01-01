# Noi Reaper Pipeline — 1.5.2

`reaper/noi_pipeline.rpr` is the normative source for the unified media workflow. Four primary modules group the broad feature vocabulary; supporting modules provide optics, focus, safe-mod, AI-provider and ecosystem policies.

## Four functional groups

- `noi_cinecore_engine.rpr` — Reaper-owned playback, transport, rational frame clock and timecode contract.
- `noi_visual_lab.rpr` — OPlague-owned filter evidence, color transforms, scopes and renderer negotiation.
- `noi_motion_review.rpr` — Reaper-owned keyframe cadence, frame stepping, A/B comparison and local review contract.
- `noi_studio_control.rpr` — Pytyliki-owned host inventory, offline safety and metric-truth policy.

`src/noi/assets/noi_pipeline_contract.v1.json` is the versioned host projection. `noi.rpr_contract.validate_rpr_sources()` verifies that all declared modules exist and expose the expected `export craft` / `yield` surface. The app does not embed a Reaper interpreter; Python builders configure the real FFplay/FFmpeg host.

## Processing order

1. Demux and decode with the installed FFmpeg build.
2. Inspect field order and apply BWDIF/YADIF when selected.
3. Restore source detail and reduce compression/noise artifacts.
4. Apply bounded, data-only user mod stages.
5. Apply optical-character approximations and a validated `.cube` LUT.
6. Apply optional focus-peaking edge overlay.
7. Select the deterministic FFmpeg scaler and retain source colour metadata where supported.
8. Present synchronized video and audio through FFplay/SDL; audio playback is not an audio-production pipeline.
9. Report source metadata, local filter evidence and unknown hardware metrics honestly.

`build_noi_studio_plan()` combines `build_cinecore_function()`, `build_visual_lab_function()`, `build_motion_review_function()` and `build_studio_control_function()`.

## Audio ownership boundary

Noi supports media audio decode/output, stream selection, volume and A/V clock offset. Mastering, loudness, EQ/effects, stems and other audio-production operations are not included; they are owned by VentuSample outside this repository.

## Honest capability labels

- BWDIF/YADIF are active FFmpeg deinterlacers; QTGMC is an optional offline reference path.
- Kalipso-Ult selects a deterministic spatial scaler from source metadata; it is not neural super-resolution.
- Smart Focus selects an edge-overlay threshold; it does not reconstruct or autofocus.
- Lens profiles are FFmpeg approximations, not physical ray tracing or depth-aware bokeh.
- AI Video Scale requires a separately installed local provider implementing `noi.ai-scale.v1`.
- GPU/VRAM/thermal/ECC/FPS/frame-time values remain unknown until a verified host adapter measures them.
