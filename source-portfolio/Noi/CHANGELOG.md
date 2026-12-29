# Changelog

## 1.5.2 — CineCore Compact / Interaction Pact

- Kept the video surface full-bleed and 16:9 while compacting routine controls into task-based groups; specialist functions remain reachable through six workspaces, the contextual inspector and the 399-action fuzzy Command Deck.
- Added a 400 ms tooltip delay, damped-spring hover response, 2 dp press depth, 50 ms critical-action guards, three recent commands, Shift/Ctrl fader increments and persistent user workspace presets.
- Added responsive workspace navigation below 1180 dp; an inspector pin protects the expanded workspace layout without changing the video viewport geometry.
- Added the machine-readable 50-rule interaction pact and `noi_visual_interaction.rpr`; all unsupported/platform-dependent requirements are identified explicitly.
- Fixed stale release metadata, package manifests and project checksums; rebuilt Linux wheel and Debian package for 1.5.2 and expanded release verification to the current 69-test suite and 32 UI invariants.
- Revalidated the live FFplay path and native C++20 helper. Windows PE/installer binaries still require a Windows x64 builder and are not claimed as produced here.
- Added an optional factual source frame counter using source FPS/duration, with persisted preference and GUI toggle coverage.
- Refined the graphite/champagne semantic palette: gold is reserved for active/focus, warnings/pending/errors keep independent status roles, and OSD/material surfaces now use tokens instead of legacy navy literals.
- Removed the duplicate Tools inspector subtitle row and aligned the live preview, design tokens, release manifest and package verification.

## 1.5.1 — CineCore Compact

- Rebuilt the playback screen around a full-client video stage. Header, metadata, timeline and transport are floating overlays and no longer take layout height away from the film.
- Condensed the top-level navigation to six task-based workspaces: Player, Image, Look, Lens, Motion and Tools. Specialist controls remain in their labelled drawers and the searchable Command Deck.
- Changed queue and inspector to mutually exclusive floating drawers; opening either one leaves the video viewport geometry unchanged and keeps the lower transport zone clear.
- Re-grouped the transport by user intent: file/queue/review on the left, stream navigation and Play/Pause in the centre, speed/mute/perceptual volume on the right.
- Fixed the idle Play halo alignment so the luminous ring and hit target share the same optical centre.
- Added middle-ellipsizing for long media paths while preserving the file extension and a useful part of the filename.
- Added regression coverage for compact media labels and expanded GUI smoke checks for drawer geometry, six-workspace navigation and hidden queue defaults.
- Made the GUI smoke verifier automatically start Xvfb when the configured display is unavailable.
- Removed redundant workspace tabs from inside the inspector; contextual Tools pages remain tabbed, giving the active settings more room.
- Made FFplay filter-graph updates atomic and idempotent; unchanged scaler/hardware-decoder settings no longer trigger an unnecessary process restart after media probing.
- Updated release metadata, screenshots, documentation and Windows packaging references to 1.5.1. No feature removal: the Command Deck still indexes the specialist action catalogue.

## 1.5.0 — CineCore Visual Covenant

- Implemented the user-supplied Visual Covenant as runtime behavior: video-first chrome auto-hide, an always-interactive 44 px timeline target, independent base/overlay/control layers and prioritized playback states.
- Rebuilt the time axis as a precision canvas with frame snapping, nearby local review-marker snapping, hover time preview and keyboard navigation.
- Added hotkey OSD, 1.8-second seek feedback, visible focus traversal, 160 ms critical-action debounce and immediate Play/Pause state feedback.
- Changed volume to a perceptual dB fader mapped safely to the existing FFplay 0–100 engine level; stored levels remain backward compatible.
- Added semantic UI color tokens, pending/error/status roles, high-contrast preference plumbing and reduced-motion handling.
- Kept decode/video rendering, OSD and controls in separate layers; no shader/GPU/AI capabilities are claimed without a working backend.
- Added a machine-readable verification contract and tests for contrast, timing, state priority, volume curve and seek snapping.

## 1.2.1 — Signal Cinema / Aurora Cut

- Rebuilt the workspace composition around a two-band header, centered navigation, compact media metadata, a 7-action vertical tool rail, wider 16:9 viewport and narrower inspector.
- Refined the visual system to midnight navy, champagne gold and cool-ice technical accents with clearer spacing and calmer surface contrast.
- Added bundled cinematic placeholder artwork for the idle player state; artwork is local and does not replace or cover the real FFplay video surface.
- Reworked transport hierarchy and play/pause emphasis while keeping seek, A/B, frame markers, speed, volume, mute and fullscreen behavior.
- Added direct top navigation to Player, Looks, Lens, Motion, AI Scale, Tools and Monitor workspaces.
- Added the placeholder PNG to source/package manifests. Playback remains FFplay/FFmpeg; no decorative telemetry or unavailable AI/GPU features are claimed.

## 1.2.0 — Signal Cinema

- Unified the active GUI around the Signal Cinema design system: graphite surfaces, high-contrast text, one signal-yellow accent, a 16:9 viewport, bento inspector and centered transport.
- Consolidated supplied concept art and HTML/Qt visual experiments into one implemented Tk/ttk frontend and a versioned token file. No prototype is presented as a live playback shell.
- Removed the audio-production/mastering pipeline from Noi. Stream selection, volume and A/V sync remain in the media player; mastering and stems remain external in VentuSample.
- Replaced the old Motion & Audio Studio integration with Reaper-owned Motion & Frame Review.
- Added −10/+10, A/B and frame-marker quick actions to the transport.
- Versioned Windows packaging scripts and installer recipe for 1.2.0. Windows binaries require a Windows build host and a complete FFmpeg runtime.


## 1.1.0 — 2026-12-28

- Consolidated the long media/production requirements into four cohesive function groups: CineCore Engine (Reaper), Visual Lab (OPlague), Motion & Audio Studio (VentuSample) and Studio Control (Pytyliki).
- Added 686 unique feature tags with per-function active/conditional capability separation and versioned JSON contracts.
- Added four normative `.rpr` domain modules and wired them into `noi_pipeline.rpr` and the pipeline contract.
- Added `noi.studio_fabric`: one Visual Lab filter-graph builder now drives the existing GUI; exposed complete four-function plan and offline feature-catalog CLI reports.
- Added rational-frame SMPTE timecode with 29.97/59.94 drop-frame support, deterministic keyframe interpolation and RGB/luma histogram, waveform-envelope and vectorscope sample analysis.
- Added a dependency-light C++20 native core with CMake and a passing CTest smoke test.
- Made integration states truthful: standalone Pytyliki/OPlague are local fallbacks; VentuSample is an in-process FFmpeg audio bridge. Unknown GPU/VRAM/thermal/ECC/FPS metrics remain null.
- Retained FFplay/FFmpeg playback and the existing Tk shell; Qt6 was not available for a verified frontend build and is not claimed active.
- Verified 51 Python tests and the native C++20 build. No GitHub repository was modified.

## 1.0.3 — 2026-12-28

- Replaced MPV/libmpv playback dependency with Noi's FFplay/FFmpeg process backend; embedded SDL video surface on Linux/X11 and Windows/Win32, with a native-window fallback on unsupported desktops.
- Verified a real MP4 with video and audio streams: decode/play, pause, seek/restart and stop; fixed the X11 error-handler lifetime and window-discovery race found by the live smoke test.
- Restyled the desktop as smoked graphite glass with satin borders, layered soft shadows, subtle edge reflections and muted champagne accents; removed neon colours from the active interface. Windows 11 optionally requests dark Mica at the outer window.
- Added a real FFmpeg edge-colour focus-peaking filter. GLSL files are clearly labeled as future compositor assets and are not reported as active FFplay shader passes.
- Removed live external-audio add controls because FFplay cannot mix a second file into an active stream; documented offline mux as the safe path.
- Updated native package metadata and release workflows to require FFmpeg/FFplay, never MPV.

## 1.0.2 — 2026-12-28

- Rebuilt the desktop shell around a centered 16:9 video stage with a resolution-aware window size and per-monitor DPI setup.
- Changed the permanent wide queue into an on-demand drawer, moved secondary workspaces into a nested Tools area and reduced persistent controls to a compact rail and transport dock.
- Added a searchable Command Deck with direct access to playback, frame navigation, aspect ratios, zoom, rotation, sync, subtitle/audio timing, hardware decode choices, every shipped LUT, optical profile, scaler, deinterlacer, color mode, focus mode, audio profile, shader and built-in mod.
- Replaced the old 9-tab inspector with 5 top-level workspaces while retaining access to all existing tools.
- Removed the Kungen and Potreby products and workflows from the GUI, integration manifest, release gate and Reaper contracts. The local frame-review feature remains product-neutral.
- Kept the video viewport native-resolution and aspect-fitted; no screenshot or bitmap upscaling is used for the video surface.

## 1.0.0 — 2026-12-28

Initial Noi release baseline.
