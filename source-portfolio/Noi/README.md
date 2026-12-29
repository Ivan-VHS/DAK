# Noi 1.5.2 — CineCore Compact

**Noi** is an offline-first desktop video player built around FFplay / FFmpeg. This release repairs the playback layout and condenses navigation without removing specialist functions.

## Compact, full-bleed interface

The film owns the entire 16:9 client stage. Header, media metadata, time axis and transport are independent floating control surfaces; they no longer take height away from the video. Queue and inspector open as floating drawers and do not change the video viewport geometry.

![Noi 1.5.2 — compact CineCore player](docs/screenshots/Noi-1.5.2-compact-player.png)

The six workspaces are **Player**, **Image**, **Look**, **Lens**, **Motion** and **Tools**. Queue, Command Deck, inspector and fullscreen remain fixed in the header. The lower transport is grouped by task: open/queue/review on the left, stream movement in the centre, speed/mute/volume on the right.

The queue and Tools drawer are examples of the advanced workspaces:

![Noi 1.5.2 — Tools drawer](docs/screenshots/Noi-1.5.2-tools-drawer.png)

Live media playback was also captured from an embedded FFplay session (the timestamp is rendered by the running player):

![Noi 1.5.2 — live playback](docs/screenshots/Noi-1.5.2-live-playback.png)

See [`docs/COMPACT-CINECORE-UI.md`](docs/COMPACT-CINECORE-UI.md) for the layout map and the full feature-to-workspace matrix. The 50-point input/interaction recommendations are tracked in [`docs/INTERACTION-PACT.md`](docs/INTERACTION-PACT.md); rules that require a GPU compositor, native accessibility bridge or specialized hardware are explicitly marked rather than represented as completed.

### All player functions remain available

- **Player:** local file and URL open, playlist/queue, play/pause, previous/next item, seek, frame-step, playback speed, A/B loop, screenshot and fullscreen.
- **Image:** contrast, brightness, saturation, sharpen, denoise, banding reduction, presets, HDR/tone controls and source metadata.
- **Look:** 150 local LUTs across 15 categories, shader asset library, saved A/B/C picture arrangements.
- **Lens:** 27 optical profiles and focus assist.
- **Motion:** scaling profiles, deinterlacing, cadence and frame-review markers.
- **Tools:** 33 safe data-only mods, audio/subtitle stream selection, A/V sync and delay, ecosystem diagnostics and stream information.
- **Command Deck (`Ctrl+K`):** fuzzy-searchable inventory of 399 actions, with the three most recent commands, detailed seek/speed/aspect/zoom/rotation choices, hardware-decoder preferences, all LUTs and profiles, subtitles and accessibility options.
- **Compact interaction:** six workspaces collapse into a single menu below 1180 dp; a pinned inspector keeps the expanded navigation. Tooltips wait 400 ms, hover uses a damped spring, critical actions debounce at 50 ms, custom workspace presets persist, and Shift/Ctrl adjust fader precision.

The small set of always-visible controls is intentional; specialist actions are grouped in labelled workspaces and remain searchable. The UI is compact, not feature-trimmed.

## Visual and interaction contract

The graphite/champagne palette is semantic: champagne is reserved for active/focus states, while pending, warning, success and error each retain separate status roles.

- **Layer_Base:** native FFplay video surface, source-aspect fitted and full-bleed.
- **Layer_Overlay:** timecode OSD, seek preview, buffering and persistent errors.
- **Layer_Control:** header, metadata, seek, transport, volume and optional drawers.
- 44 px seek target with frame and nearby review-marker snapping; the timeline stays interactive when chrome is hidden.
- 2.4 s auto-hide in playback; pointer motion over the embedded video restores the UI.
- Perceptual dB volume fader, monospace timecodes, optional persisted source-frame counter (`Ctrl+Shift+F`), high-contrast option and reduced-motion behavior.
- Long source names are shortened in the middle so file extensions remain visible.
- Playback-state precedence is Error > Buffering > Paused > Playing.

## Playback engine and honest capability boundaries

FFplay / FFmpeg owns demux, decoding, video presentation, audio output and A/V synchronization. MPV is not used. Audio playback, track selection, volume and A/V sync remain in Noi; audio mastering, stems and production effects belong in VentuSample.

- HDR and hardware decoding depend on the actual FFmpeg build, GPU driver and display.
- AI scaling is enabled only when a compatible local backend is installed. Otherwise it is reported as unavailable.
- GLSL assets remain future compositor resources; the active FFplay renderer does not claim to execute them as live shader passes.
- GPU, VRAM, thermal and render-time metrics are not fabricated when no measured adapter exists.
- Scope previews are explicitly design previews, not live waveform/vectorscope telemetry.

## Native C++20 helper core

`native/` contains a dependency-light helper library for rational-frame timecode, keyframe evaluation and RGB scope analysis. Build and test it with:

```bash
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native --output-on-failure
```

The active desktop shell remains Tk/ttk with custom native Canvas controls; the C++20 helper library is not misrepresented as a complete GUI port.

## Run from source

### Windows

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -e .
.\.venv\Scripts\python.exe -m noi
```

### Linux

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -e .
python -m noi
```

Python 3.10+ with Tk and FFmpeg (`ffplay`, `ffmpeg`, and preferably `ffprobe`) are required. Noi looks for FFplay in its app directory, `NOI_FFMPEG_DIR` or `PATH`.

## Verification

```bash
python -m noi --self-check
python -m noi --verify-ui-contract
python -m noi --release-check
python scripts/verify_ui_contract.py
python scripts/verify_gui.py
python -m pytest -q
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native --output-on-failure
python scripts/verify_release_artifacts.py
```

`verify_gui.py` automatically launches under Xvfb when Linux has no working display connection.

## Built Linux packages

The archive also contains verified Linux install artifacts in `release/`:

- `release/Noi-1.5.2-amd64.deb` — Debian/Ubuntu package with a system launcher, desktop entry and icon. Dependencies include Python/Tk, Pillow and FFmpeg.
- `release/noi_video_player-1.5.2-py3-none-any.whl` — Python wheel with the app and its media resources.

See [`release/README.md`](release/README.md) for installation commands and exact package boundaries.

## Windows EXE and installer

The archive includes `Build-Noi-Windows.cmd`, the PowerShell PyInstaller build and the Inno Setup 6 recipe. Build on Windows 10/11 x64 with Python 3.10+ (Tk enabled), a full shared FFmpeg `bin` runtime and Inno Setup 6:

```powershell
$env:NOI_FFMPEG_DIR = 'C:\Tools\ffmpeg\bin'
.\Build-Noi-Windows.cmd
```

Expected outputs:

- `dist\Noi\Noi.exe` — onedir app, with its PyInstaller runtime and FFmpeg DLLs beside it.
- `dist\installer\Noi-Setup-1.5.2-x64.exe` — Inno Setup installer.

These Windows binaries are not included as prebuilt files from this Linux build. The recipe verifies the FFmpeg binaries and runtime DLLs and refuses to produce a knowingly incomplete package.

## Privacy, licensing and provenance

Noi is local-first: no account, ads, analytics or telemetry service. App code is MIT. FFmpeg is a separate third-party project; redistribution obligations depend on the exact FFmpeg binary distribution. See `LICENSE`, `THIRD_PARTY_NOTICES.md` and `SECURITY.md`.
