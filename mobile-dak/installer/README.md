# DAK Launcher

The Install Center is presented as the unified **DAK Launcher** for DAK desktop and DAK ANTHEM mobile.

## Visual direction

The browser launcher follows the approved flat concept:
- black fixed navigation rail with the yellow DAK duck mark;
- chalk-white work surface and bold black typography;
- large DAK and DAK ANTHEM installation cards;
- warm-yellow active states, navigation selection and accents;
- a compact four-item feature strip;
- responsive navigation and cards for desktop, tablet and phone.

All artwork is inline/local SVG. No remote fonts, remote images, heavy frameworks or runtime dependencies are required.

## PC use

Serve the repository root:

    python -m http.server 8000

Open:

    http://localhost:8000/mobile-dak/installer/

The Overview screen provides the DAK PC and DAK ANTHEM mobile setup paths. Installation, device profile, application catalogue, game catalogue, settings, system information and recovery screens are available from the left navigation.

The application and game catalogue links open the existing DAK ANTHEM mobile shell instead of presenting fabricated local catalogue data.

## Mobile use

Open the same URL from a phone browser. The desktop navigation becomes a compact horizontal rail, installation cards stack vertically, and the feature strip reflows to two columns. The installed PWA uses the same launcher identity and icon.

The Android Compose selector remains a compact, touch-first UI because a phone screen cannot use the desktop sidebar layout.

## Compatibility and safety

The supported-device catalogue remains empty until a physical reference phone has been qualified. Matching requires manufacturer, exact model, codename, SoC and vendor firmware baseline.

Browser-side canWrite remains false. The UI does not unlock bootloaders, repartition storage, flash images, change boot order or write boot slots. A signed device image, verified restore path and separately reviewed native host adapter are required before a write path can be implemented.

## Verification

    node --check mobile-dak/installer/app.js
    node --test mobile-dak/installer/installer-contract.test.mjs
    node -e "JSON.parse(require('fs').readFileSync('mobile-dak/installer/manifest.webmanifest','utf8'))"

No privileged host operation is performed by the browser interface.
