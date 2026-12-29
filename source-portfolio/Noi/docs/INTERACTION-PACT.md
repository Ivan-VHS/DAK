# Noi 1.5.2 — Compact UI Interaction Pact

The supplied 50-point screen-quality specification is stored as a versioned contract in `design/interaction-pact-2026.v1.json` and mirrored in `src/noi/assets/interaction-pact-2026.v1.json`. Its Reaper source counterpart is `reaper/noi_visual_interaction.rpr`.

## Implemented in this build

- 4 dp base sizing with 8 dp minimum layout rhythm and density-aware `_px()` sizing.
- A 44 px timeline hit target that remains available while playback chrome hides.
- 400 ms hover tooltips; immediate hover material response; a 2 dp depressed button face.
- Damped-spring hover physics with an explicit reduced-motion bypass.
- Fuzzy subsequence ranking in Ctrl+K and a local three-item recent-action list.
- Persisted workspace presets: Cinema, Picture, Lookdev, Review, Monitoring and user-named snapshots.
- Responsive workspace navigation below 1180 dp. It collapses to a workspace menu without taking space from the video; a pinned inspector protects its expanded width.
- Shift fine-step and Ctrl coarse-step keyboard adjustment on the dB fader.
- Critical Play/Pause and Fullscreen repeat-activation guards at 50 ms.
- Live drag updates, frame/marker-aware seeking, keyboard focus ring, high-contrast/reduced-motion preferences and atomic local settings persistence.
- Startup resource/self-checks and the release contract now validate the interaction pact and the companion Reaper source file.

## Compact application model

Noi is a media player, not a layered animation editor. Onion skin, light-table canvas, layer solo/mute, audio scrub, and export crop selection are therefore recorded as `not-enabled`, not presented as hidden or completed player features. Where the current host has no reliable measurement or platform API (haptics, isolated UI VRAM budget, ICC UI profile bridge, native screen-reader tree, renderer-FPS-aware motion), the status is `platform-limited`, `partial` or `requires-hardware`.

The complete rule-by-rule implementation status is in the JSON contract. `scripts/verify_ui_contract.py` verifies that all 50 rules have unique IDs and valid status values. `src/noi/ui_runtime.py` contains the deterministic spring, fuzzy ranking, debounce, recent-action and modifier-step primitives used by the active frontend.

## Native rendering boundary

The `.rpr` module is the normative behavioral contract. This build's active playback renderer remains FFplay/SDL with a Tk/Canvas control layer and C++20 helper. `Vulkan 1.3 + HarfBuzz + native GPU compositing` is recorded as a future renderer target, not claimed as the current application backend. The CPU/software path remains available, and capability checks fail closed for unavailable GPU, AI, HDR and accessibility bridges.
