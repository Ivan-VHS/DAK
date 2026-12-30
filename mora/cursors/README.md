# DAK Signal Cursor Pack

The Mora-native cursor family uses a transparent 32×32 logical canvas, a white stroke, a graphite outline and the #FFD600 signal accent. Qt paints the vector geometry at runtime; no external SVG plugin or bitmap atlas is required.

The pack contains 16 states: arrow, text, busy spinner, wait/hourglass, horizontal resize, vertical resize, two diagonal resize directions, move, grab, precision, forbidden, link, help, select and progress.

Open the gear button in Mora to access cursor settings. The panel supports 24, 32, 40 and 48 px, pack enablement, and Busy/Progress animation preferences. Settings are stored in the local Ivan-VHS / DAK Desktop QSettings profile.

Scope is limited to Mora Qt windows. The host window manager still owns resize cursors on native window borders, host-owned system dialogs, and the system pointer outside Mora.
