# Repository provenance — Noi 1.5.2

The release is based on the available Noi 1.1.0 source archive plus the supplied GUI concepts, `Noi-Player-01-Brutalist-Terminal.html`, `Noi-Player-02-Frosted-Glass-Float.html`, `Noi-Player-GUI-Stand.html`, the Qt 6/QML GUI-only prototype archive (`noi-player-gui`), and the Sovereign multi-framework GUI archive (C++20/Qt6, Rust/Slint, C#/Avalonia, WGSL, HTML and theme tokens). The Qt README explicitly identifies the bundle as UI-only with presentation-only interactions; it does not replace the existing FFplay player runtime. The three supplied reference boards are retained under `design/references/`. The working FFplay/FFmpeg host was retained as the real playback path. Design decisions from concepts were merged into the single active Tk/ttk frontend; the prototypes are not shipped as parallel app shells.

| Domain | Retained in Noi | Boundary |
|---|---|---|
| Reaper | `.rpr` contracts, timecode and frame-review helpers | Full native Reaper compiler/runtime is not included as an application runtime. |
| OPlague | Video filter graph, LUT/optics/scopes contracts | External process not connected. |
| Pytyliki | Local host inventory, settings and release evidence | External process not connected. |
| VentuSample | External ownership declaration only | Audio mastering/effects code is not bundled. |
| Visual GUI experiments | Design tokens, concept reference art and final design notes | Standalone HTML, Qt/QML, Slint, C#/Avalonia and C++ mockup frontends are not shipped as competing app shells; their useful layout and control ideas are captured in the final GUI design notes and token set. |

Removed from Noi: `src/noi/audio_pipeline.py`, `tests/test_audio_pipeline.py`, the FFmpeg audio-mastering profile test, audio profile settings/UI/command-palette entries and the obsolete `Motion & Audio Studio` Reaper integration. Ordinary audio playback, audio stream selection, volume and A/V sync were preserved.
