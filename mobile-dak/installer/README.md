# DAK ANTHEM Install Center

The Install Center is a responsive, full-screen setup surface for desktop, tablet and phone browsers. It is linked from the DAK ANTHEM mobile shell and can be installed as a standalone PWA where browser support allows it.

## What it does today

- Presents the PC setup flow and mobile OS-selection screen in one adaptive interface.
- Collects an optional local device profile (manufacturer, exact model, codename, firmware and bootloader state).
- Checks that profile against supported-devices.v1.json.
- Displays the boot, image, backup and native-host gates.
- Keeps installation, partitioning, bootloader unlocking and boot-slot writes disabled.

The supported-device catalogue is intentionally empty. No reference phone has been selected and no DAK ANTHEM device image is claimed to be bootable. A universal Android flasher is not realistic: boot chains, partition layouts, vendor firmware and signed boot paths vary by exact device.

## PC use

Serve the repository root over HTTP:

    python -m http.server 8000

Open:

    http://localhost:8000/mobile-dak/installer/

For a native PC installer, a trusted host must implement the versioned bridge contract. A normal browser page cannot safely flash an arbitrary phone or bypass a vendor bootloader.

## Android use

The Android companion contains an in-app OS selector preview. It makes a local UI selection only; it cannot change the firmware boot menu until the selected device has a qualified native boot-manager integration.

## Native host boundary

The browser checks only for window.DAKAnthemInstallerHost.getStatus(). The expected response is described by contracts/installer-host.v1.json. A host must be authenticated, signed, versioned, fail closed and expose the minimum capabilities required by the selected device port. The current DAK ANTHEM build does not ship such a host adapter.

## Verification

    node --check mobile-dak/installer/app.js
    node -e "JSON.parse(require('fs').readFileSync('mobile-dak/installer/manifest.webmanifest','utf8'))"
    node -e "JSON.parse(require('fs').readFileSync('mobile-dak/installer/supported-devices.v1.json','utf8'))"

No flash, unlock, format, partition or boot-order operation is implemented by this UI.