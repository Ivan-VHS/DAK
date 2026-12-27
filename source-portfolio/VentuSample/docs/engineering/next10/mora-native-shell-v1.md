# NEXT-10 — Mora Native Shell / VentuSample

**Task:** Apply the shared navigation/workspace/inspector composition to the native Qt 6 workstation.

## Known / Inferred / Unknown

- **Known:** VentuSample is a Qt Widgets desktop application with a C++20 UI and offline C++20/C11 audio implementation.
- **Known:** Existing generator, WAV/MIDI export, presets, worker thread and audio processing must remain intact.
- **Known:** The product is local/offline and does not expose live audio-device or realtime-hosting behavior.
- **Inferred:** A resizable Qt splitter can provide three native zones without changing the audio domain model.
- **Unknown:** Exact panel balance at every OS scale factor until tested on Windows/Linux/macOS.

## Rolling NEXT-10

| # | Outcome / gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect the Qt host, theme tokens, current tabs and UI tests | Keep the generator's ownership and signal flow unchanged | High | Verified |
| 2 | Define shared shell panel metrics in Mora theme tokens | Maintain 44 px controls and central workspace minimum | High | Verified |
| 3 | Compose a left navigation list and central tab workspace | Navigation must follow the existing tab index | High | Verified |
| 4 | Add a right inspector for live session parameters | Display only current widget values, no inferred audio state | High | Verified |
| 5 | Synchronize navigation selection with tab changes | Avoid signal loops with QSignalBlocker | High | In progress |
| 6 | Bind inspector values to style, target, BPM, length, rate and export path | Refresh on field changes and preserve text wrapping | High | Ready |
| 7 | Theme panel surfaces and splitter handles with existing Mora palette | Keep semantic status colors unchanged | High | Ready |
| 8 | Extend UI material tests and run Qt/C++ test suite | Qt availability determines desktop target coverage | Medium | Ready |
| 9 | Check manifests and verify offline-only / no-device-I/O boundary | Do not advertise realtime audio, VST/AU or driver support | High | Ready |
| 10 | Review the complete diff and open PR | Do not merge before CI and review | High | Ready |

## Implementation evidence

The Qt host keeps its existing three tabs and places them in a user-resizable native splitter. The new inspector reads the live parameter controls; it does not call the renderer or introduce audio-device access.
