## Native workspace visual system · 2026-12

The native Qt 6 Widgets host presents the Mora desktop as a responsive 16:9-first
workspace. Its composition combines the strongest practical parts of the visual
references: a compact system strip, persistent workspace selection, searchable
application library, pinned shortcuts, a clear action dock, and a narrow context
rail. It uses the repository's black / chalk / signal-yellow color contract:
`#050505`, `#141414`, `#1F1F1F`, `#3A3A3A`, `#FFFFFF`, `#B8B8B8`,
and `#FFD600`.

The UI is built from native Qt Widgets and layouts; it does not embed a browser,
WebView, or raster screenshot. Cards reflow from the available viewport width,
text and controls remain vector-rendered, and display telemetry reports the
actual host screen dimensions and device-pixel ratio. The layout therefore
scales on high-DPI and 8K displays without a fixed 1440-pixel canvas. The
16:9 composition is a preferred desktop proportion, not a reason to clip
non-standard displays.

The catalog distinguishes embedded native panels, installed packages,
launchable processes, and unported specifications. The current process/window
manager remains the host OS; this presentation does not claim that the Duck
kernel compositor or a native kernel session is already active.

The offscreen `native-desktop-smoke` test now validates the required shell
regions and workspace selector before returning success.
