# Noi 1.5.2 — Compact CineCore workspace

## Design goal

Keep the film visually dominant while retaining the complete player toolset. The player is not a wall of studio buttons: routine transport stays visible, specialist functions open only when requested, and advanced actions remain reachable through their labelled workspace or the Command Deck.

## Screen map

### Base layer

- One full-client video stage with a 16:9 launch geometry.
- Source display aspect is fitted inside the stage; the movie is never cropped just to create space for controls.
- The decoded video surface is not resized to make room for the header, timeline, transport, queue or inspector.

### Floating control layer

- **Header:** brand, six compact workspaces, queue, Command Deck, inspector and fullscreen.
- **Media strip:** shortened source name plus factual source/HDR/FPS/decode badges. Unknown values remain unknown; no fabricated GPU telemetry.
- **Timeline:** full-width 44 px target, fixed timecode positions and frame/marker snapping. It remains available when the rest of the chrome auto-hides.
- **Transport:** left cluster (open, queue, A/B, frame marker), centre cluster (previous, −10 s, play/pause, +10 s, next), right cluster (speed, mute, perceptual dB volume).
- **Drawers:** queue and inspector float above the video and never steal its width or height. Their lower edges stop above the transport zone. The inspector does not repeat the global workspace tabs; only contextual Tools subpages use a tab row.

## Six compact workspaces

| Workspace | Contents |
|---|---|
| Player | Local/URL playback, queue, transport, frame stepping, A/B, snapshots and fullscreen |
| Image | Picture adjustments, presets, HDR/tone controls, denoise, deblock and sharpen |
| Look | 150 local LUTs in 15 categories, shader assets and A/B/C picture arrangements |
| Lens | 27 optical profiles and focus assist |
| Motion | Scaling profiles, deinterlacing, cadence and frame-review markers |
| Tools | 33 safe data-only mods, audio/subtitle tracks and sync, review tools, diagnostics and stream information |

The Command Deck (`Ctrl+K`) indexes the action catalogue, including seek, speed, aspect, zoom, rotation, subtitle, sync, hardware-decoder preference, LUT, optical profile and accessibility options. The compact header is a navigation summary, not a feature reduction.

## Motion and input

- Chrome auto-hides after 2.4 seconds of playback inactivity; pointer activity over the embedded video child restores it.
- Hover feedback is short; reduced-motion disables nonessential animation.
- The idle play seal pulses concentrically. Its halo and hit target share the same optical centre.
- Focusable controls retain keyboard navigation and tooltips.
- Long source names are middle-ellipsized so extensions and useful identity remain visible.
- FFplay receives an atomic media filter graph; unchanged graph/scaler settings do not trigger a redundant player restart after asynchronous metadata probing.

## Verification

`python scripts/verify_gui.py` starts Xvfb automatically when Tk cannot connect to the current Linux display. The check verifies the 16:9 window/stage, six header workspaces, five stacked inspector pages, five contextual Tools pages, all seven contextual rail actions, 44 px seek target, floating drawer non-interference and full Command Deck inventory.


## Sovereign compact additions (1.5.2)

- The optional source frame counter is shown in the top metadata rail only when enabled; it uses ffprobe-derived FPS and media duration, and displays an em dash when source metadata is unknown. Toggle with `Ctrl+Shift+F` or Command Deck.
- Semantic surfaces use infernal graphite/charcoal. Champagne gold is reserved for active selection, focus and intentional state; warning, pending, success and error retain distinct status colors.
- 8 dp major grid, 16 dp functional group gap, 44 dp target, 400 ms tooltip and 50 ms critical-action debounce are declared in the versioned UI tokens and Reaper visual contract.
- Safe-area/camera-gate overlays are not simulated with FFmpeg draw filters: true over-video guides need a transparent native compositor surface above SDL. This remains an explicit native-backend requirement.
- Animation-editor-only onion-skin, light-table, layer solo/mute and export-region authoring are not claimed as playback features. Review markers, frame stepping, A/B compare and source-frame snapping are the corresponding playback tools.


### Sovereign graphite palette and frame metadata (1.5.2)

- Semantic champagne accent is reserved for active/focus states; brushed-metal champagne is a separate material token.
- The optional frame counter uses source FPS and duration only, is hidden by default, and persists its preference.
- Tools inspector title copy no longer repeats the contextual tab labels; tabs remain the single navigation row for Mods, Review, Tracks, System and Info.
