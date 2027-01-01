# Noi 1.5.2 — Sovereign CineCore Release Status

**Release:** Sovereign CineCore / Graphite & Champagne  
**Target:** Windows and Linux desktop source release  
**Verification environment:** Linux x86_64, Python 3.13, GNU C++ 14.2.0, FFmpeg/FFplay/ffprobe, Tk under Xvfb.

## Verified in this environment

- Python test suite: **69 passed** (`PYTHONPATH=src python -m pytest -q`).
- `noi --self-check`: passed; 15 LUT categories, 150 LUTs, 12 standard shader resources, 27 lens profiles and 33 safe data-only mods.
- `noi --release-check`: **PASS WITH WARNINGS**; no hard failures. A compatible local neural AI upscaler is not installed, so AI scaling remains unavailable.
- UI contract: **32/32 invariants passed**; all 50 color rules and 50 interaction rules loaded and audited. WCAG AA contrast ratios pass; official APCA calibration still requires a target display.
- GUI smoke test: passed under Xvfb. It verifies the 16:9 stage, six workspaces, five Tools subpages, seven contextual rail actions, full-bleed floating drawers, responsive layout, and source frame-counter on/off behavior.
- Native C++20 helper: CMake Release build succeeded; **CTest 1/1 passed**.
- Live playback: generated MP4 with audio/video streams opened via FFplay; playback position advanced; the rendered timecode advanced during capture. The Xvfb environment used a dummy audio device, so physical acoustic output is not certified here.
- Linux wheel: rebuilt with the locally available setuptools/wheel toolchain; contents verified, including all 150 LUT files.
- Debian package: rebuilt with `dpkg-deb`; package metadata, launcher, desktop entry and resources inspected.
- Release verifier: checks all required files, local Markdown links, version metadata, wheel contents, Debian archive signature and SHA-256 inventory.

## Compact GUI and player controls

- Video owns the full 16:9 client stage; header, metadata, OSD, timeline and transport float above it.
- Queue and inspector are mutually exclusive drawers. Opening them does not shrink the video viewport.
- Six workspaces: Player, Image, Look, Lens, Motion and Tools. Five contextual Tools pages provide Mods, Review, Tracks, System and Info.
- Command Deck: 399 fuzzy-searchable actions; three recent tools and named workspace presets persist locally.
- Playback chrome auto-hides after 2.4 seconds. A 44 px time-axis hit target remains available; seek snapping uses source FPS and local review markers.
- Optional frame counter uses source FPS and duration only, is hidden by default, and persists its preference (`Ctrl+Shift+F` or Command Deck).
- Volume uses a perceptual dB fader, with Shift/Ctrl fine/coarse adjustment. Critical actions debounce at 50 ms; tooltips appear after 400 ms.
- Semantic color tokens use graphite surfaces, neutral text, champagne active/focus states and independent warning/pending/error status colors.
- Tools page navigation is not duplicated in the inspector header; the contextual subpage notebook is the only tab row.
- FFplay filter-graph changes are atomic/idempotent; unchanged scaler and hardware-decoder values do not restart playback.

## Feature inventory

- 150 LUTs across 15 categories; 12 standard shader resources and 3 focus resources.
- 27 optical profiles, 33 safe data-only mod packages and 11 Reaper domain modules.
- Audio playback, stream selection, volume and A/V synchronization remain in Noi. Audio mastering/production is out of scope.
- The native C++20 helper provides rational timecode, keyframe evaluation and image/scope analysis; it is not the active desktop GUI renderer.

## Known platform and capability limits

- No compatible local neural AI upscaler is installed.
- Scope artwork is illustrative, not live waveform/vectorscope telemetry. GPU, VRAM, thermal, frame-time and decoder-latency values are not fabricated without a measurement adapter.
- The active frontend is Tk/ttk + Canvas and FFplay/SDL. It is not yet the specified C++23/Vulkan 1.3/HarfBuzz native GUI renderer; `.rpr` files define versioned integration contracts, not a production Reaper compiler/runtime.
- Safe-area and camera-gate guides need a native alpha-composited overlay above the SDL child; they are documented as platform-limited rather than implemented as decoder filters.
- HDR UI mastering, ICC-aware display adaptation, OLED pixel shift, a complete native screen-reader/UI Automation tree and official APCA/colour-vision certification require target-platform work and hardware validation.
- Windows `.exe` and Inno Setup installer binaries are not built on this Linux host. Windows build scripts and release workflow are included, but a configured Windows x64 runner with Python/Tk, full shared FFmpeg runtime and Inno Setup 6 must execute them.

## Linux packages

- `release/Noi-1.5.2-amd64.deb` — Debian/Ubuntu package with launcher, desktop entry, icon and application resources.
- `release/noi_video_player-1.5.2-py3-none-any.whl` — Python wheel with app modules and packaged media assets.

## Windows build

On Windows 10/11 x64 with Python 3.10+ (Tk enabled), a complete shared FFmpeg `bin` directory and Inno Setup 6:

```powershell
$env:NOI_FFMPEG_DIR = 'C:\Tools\ffmpeg\bin'
.\Build-Noi-Windows.cmd
```

Expected outputs: `dist\Noi\Noi.exe` and `dist\installer\Noi-Setup-1.5.2-x64.exe`. These Windows PE files are not included as prebuilt artifacts in this Linux release.

No GitHub writes, commits, pushes or remote releases were performed by this local packaging task.
