# Noi 1.5.2 feature matrix

A feature is **Implemented** only when an executing local function or playback command exists. **Engine-dependent** varies with the installed FFmpeg build, OS, GPU, driver or display. **Extension** means that a versioned contract or asset exists but the provider is not active in this archive.

| Area | Status | Current implementation / boundary |
|---|---|---|
| FFmpeg playback, queue, play/pause/seek | Implemented | FFplay process adapter; FFmpeg demux/decode and SDL output |
| A/B loop, frame-step, stream selection | Implemented / engine-dependent | FFplay transport; source/codec support depends on the build |
| Rational-FPS timecode | Implemented | Python and C++20 helpers; drop-frame labels for 29.97/59.94 |
| Visual filter graph | Implemented | Unified `build_visual_lab_function`; GUI uses the same graph builder |
| Deinterlace, cleanup, sharpen, denoise, deband | Implemented / engine-dependent | FFmpeg BWDIF/YADIF, hqdn3d, unsharp, deband and local filter probe |
| LUT and optics | Implemented | 150 `.cube` LUTs and 27 FFmpeg lens-character recipes |
| Focus peaking | Implemented | FFmpeg edge-colour filter; not autofocus |
| Numerical scopes | Implemented | RGB/luma histograms, waveform envelopes and vectorscope density from supplied RGB samples |
| Keyframe evaluation | Implemented | Deterministic hold/linear/eased numeric tracks in Python and C++20 |
| On-twos/on-threes and onion-skin | Timing model / extension | Cadence and review model; no full cel-animation editor or engine export |
| Audio/subtitle stream selection | Engine-dependent | FFplay stream selection; ordinary audio playback and A/V sync remain part of video playback |
| Subtitle formats | Engine-dependent | Stream selection and FFmpeg subtitle workflows; format support depends on build |
| HDR source metadata | Implemented | ffprobe metadata inspection; not equivalent to HDR output negotiation |
| HDR10+/Dolby Vision output | Engine-dependent / extension | No Dolby Vision renderer claim; OS/GPU/display path must be verified |
| GPU decode / zero-copy / VRAM telemetry | Engine-dependent / extension | Hardware APIs are listed from FFmpeg; unavailable metrics stay null |
| GLSL/HLSL/SPIR-V and native GPU compositor | Extension / assets | FFplay has no MPV FBO/GLSL hook; shader assets are not active passes |
| AI Scale / RIFE / local models | Extension | Requires a separately installed real-time local provider |
| C++20 native core | Implemented | CMake static core + CTest smoke tests; no external dependencies |
| Qt6 Widgets/QML, ImGui, Slint | Optional frontend directions | Current shipping shell remains Python/Tk; Qt6 was not available for build verification |
| Pytyliki / OPlague / VentuSample integration | Contract / in-process bridge | Explicit local adapter roles; no sibling repository clone or mutation |
| Offline / zero telemetry | Implemented | No telemetry, account, remote library, ad or cloud inference requirement |
| Snapshot/rollback and signed packaging | Contract / build hooks | Checksums and atomic config writes exist; signing needs publisher tooling |

The 661-tag four-function feature catalogue lives in `integrations/feature_catalog.v1.json`. Its `active` and `conditional` arrays distinguish working code from backend-dependent direction.

Audio production profiles, loudness analysis, mastering effects and stems are intentionally not part of Noi; those capabilities belong to VentuSample. Ordinary video audio playback, stream selection, volume and A/V sync remain included.
