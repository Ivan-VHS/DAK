# DAK System Launcher

The launcher is the shared setup surface for **DAK desktop on PC** and **DAK ANTHEM on mobile**. It adapts from a desktop install-center layout to a touch-first phone selector.

## Visual direction

The BLACK CASE interface takes its shape language from a compact, open hardware case: rounded matte-black surfaces, a restrained tactile texture, clear white typography and a warm-yellow status accent. The browser illustration is vector-based and local; it does not load remote artwork or fonts.

## PC use

Serve the repository root over HTTP:

    python -m http.server 8000

Open:

    http://localhost:8000/mobile-dak/installer/

The page provides the DAK PC and DAK ANTHEM mobile selection paths, device profile review, compatibility status and recovery checklist. It is a host-side setup UI, not a bootable installer by itself. A trusted PC host must provide the signed, versioned native bridge before any system-writing capability can exist.

## Android use

The Android companion includes the same four local choices:

- DAK desktop
- DAK ANTHEM mobile
- Existing Android
- Recovery

The selector is a local UI choice only. It does not modify firmware, boot order or device storage.

## Device compatibility and native host

The supported-device catalogue is intentionally empty until a physical reference phone has a completed device port. Phone matching requires the exact manufacturer, model, codename, SoC and vendor firmware baseline.

The browser checks only for window.DAKAnthemInstallerHost.getStatus(). The host response is described by contracts/installer-host.v1.json. A host must be authenticated, signed, versioned, fail closed and expose the minimum capabilities required by the selected device port. The current DAK ANTHEM build does not ship such a host adapter.

## Safety boundary

- Browser-side canWrite is permanently false.
- Installation, partitioning, bootloader unlocking, flashing, rollback and boot-slot writes are disabled.
- Unknown devices and unknown host capabilities are denied.
- An exact device port, signed release image, native adapter and physical recovery evidence are required before a device-specific installation path can be implemented.

## Verification

    node --check mobile-dak/installer/app.js
    node --test mobile-dak/installer/installer-contract.test.mjs
    node -e "JSON.parse(require('fs').readFileSync('mobile-dak/installer/manifest.webmanifest','utf8'))"
    node -e "JSON.parse(require('fs').readFileSync('mobile-dak/installer/supported-devices.v1.json','utf8'))"

No flash, unlock, format, partition or boot-order operation is implemented by this UI.
