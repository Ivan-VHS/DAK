# Noi 1.5.2 — verification record

Environment: Linux x86_64, Python 3.13, GNU C++ 14.2.0, FFmpeg/FFplay/ffprobe installed, Tk under Xvfb. This record distinguishes checks actually run here from Windows build steps that require a Windows runner.

## Results

| Check | Result |
|---|---|
| Python unit suite | **69 passed** (`PYTHONPATH=src python -m pytest -q`) |
| Asset self-check | Passed; 15 LUT categories, 150 LUTs, 12 standard shader resources |
| Release gate | **PASS WITH WARNINGS**; no hard failures; optional local AI scale provider is unavailable |
| UI contract | **32/32 invariants passed**; 50 color rules and 50 interaction-pact rules loaded; WCAG AA contrast checks pass; calibrated APCA audit remains pending |
| GUI launch and layout | Passed under Xvfb; full-client 16:9 video stage, six compact workspaces, five inspector pages, five contextual Tools pages, seven rail actions, factual frame-counter toggle, and 399 Command Deck actions |
| Responsive navigation | Below 1180 dp, six workspaces collapse to a single menu; pinning the inspector retains expanded navigation; resizing does not change the video stage geometry |
| Drawer behavior | Queue and inspector float above the full video scene, are mutually exclusive and do not shrink the video area or cover transport |
| Interaction behavior | 400 ms tooltips, spring hover, 50 ms action debounce, recent three commands, workspace presets, Shift/Ctrl fader stepping, additive settings migration and source frame-counter toggling are covered by tests/contracts |
| Native C++20 helper | CMake Release build succeeded; **CTest 1/1 passed** |
| Linux packages | Wheel rebuilt and inspected; Debian/Ubuntu `.deb` rebuilt with `dpkg-deb`; package metadata and payload inspected |
| Live playback smoke | Generated MP4 with video/audio opened through FFplay; the embedded video surface displayed the generated clip and the rendered timecode advanced during capture |
| Release artifacts | Local Markdown links, version metadata, checksum inventory and package contents validated by `scripts/verify_release_artifacts.py` |

The live playback smoke used SDL's dummy audio driver because the Linux verification container has no physical audio device. It verifies real file decode and advancing playback time, not acoustic output on a physical device.

## Visual and input contract

- `Layer_Base` is the full-client video scene. Header, metadata, OSD, seek axis and transport are independent overlays and do not consume video layout height.
- `Layer_Overlay` owns seek/time feedback, buffering and persistent error notices.
- `Layer_Control` owns navigation, transport, drawers, settings and the dB volume fader.
- The 44 px seek target remains available while the rest of the chrome auto-hides. Timecode is frame-aware; nearby review markers can be snap targets.
- Playback state priority is Error > Buffering > Paused > Playing.
- Volume uses a perceptual dB taper while retaining the existing FFplay 0–100 level mapping for compatibility.
- Queue and inspector are floating, mutually exclusive drawers; the full-bleed video stage geometry does not change when either opens.
- Compact navigation is breakpoint-driven; a pinned inspector protects the expanded layout.
- The inspector does not repeat the global workspace navigation; only contextual Tools subpages are tabbed.
- FFplay's filter graph is replaced atomically; unchanged graphs, scaler values and hardware-decoder settings do not restart playback.
- Reduced-motion and high-contrast preferences are supported. Local-only diagnostics are the default.
- Color-token contrast is checked programmatically. This is not official APCA certification and does not replace a calibrated display audit.

## Known platform limits

- Tk material animation is widget/Canvas-driven; it is not guaranteed to use GPU-composited transform/opacity layers.
- Custom controls expose keyboard focus and accessible names, but a complete native UI Automation/screen-reader tree requires a platform accessibility bridge.
- Embedded FFplay/SDL child surfaces may consume pointer events; keyboard playback controls remain available and direct pointer routing over the native child is platform-dependent.
- The FFplay adapter does not expose live waveform/vectorscope samples or decode/render latency. Scope artwork is a design preview, not live telemetry.
- HDR UI mastering, ICC-aware display adaptation, OLED pixel-shift and official APCA/colour-vision validation require calibrated target hardware.
- Haptics, UI VRAM budget, ICC UI profile adaptation and motion tied to measured render FPS are platform/hardware dependent. They are explicitly tracked in the interaction-pact status file.
- Onion skin, light-table mode, layer solo/mute and export-crop tools are animation-editor functions and are not enabled in this video player.
- Neural AI scaling remains unavailable until a compatible local provider is installed.
- The native Reaper/Vulkan 1.3/HarfBuzz renderer remains a future backend contract; the active renderer is FFplay/SDL plus Tk/Canvas controls and the C++20 helper.

## Linux artifacts

- `release/Noi-1.5.2-amd64.deb` — Debian/Ubuntu source application package with desktop launcher; it is not a standalone statically linked binary.
- `release/noi_video_player-1.5.2-py3-none-any.whl` — Python wheel with app modules and packaged assets.

## Windows artifacts

This Linux verification environment cannot produce a Windows PE executable or Inno Setup installer. The archive includes `Build-Noi-Windows.cmd`, `packaging/windows/build_windows.ps1`, `packaging/windows/Noi.iss`, dependency declarations and the Windows release workflow. A Windows x64 host must build with Python/Tk, a complete shared FFmpeg `bin` directory and Inno Setup 6. The recipe produces `dist/Noi/Noi.exe` and `dist/installer/Noi-Setup-1.5.2-x64.exe`; the EXE remains beside its PyInstaller runtime and FFmpeg DLLs.
