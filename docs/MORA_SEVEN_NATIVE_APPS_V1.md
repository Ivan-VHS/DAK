# Mora first-party applications — native local-first v1

**Date:** 2026-12-30  
**Surface owner:** Mora native Qt host  
**Policy owner:** Reaper  
**Persistence:** current-user local application data

## Delivery

The seven built-in application IDs now resolve to dedicated native Qt surfaces in mora/native/app_surfaces.cpp. They no longer fall through to the generic read-only catalogue panel.

| Application | Delivered local workflow | Explicit boundary |
|---|---|---|
| Cockos | Enumerates real host audio inputs and outputs through Qt Multimedia when that module is present; reacts to device-list changes. | Read-only inventory. No recording, mixing, plugin host, volume mixer or device routing. Audio production remains owned by VentuSample. |
| Kavun | Opens a selected local image folder, renders bounded thumbnails and previews, keeps a local favourites list, and rotates only the preview. | Originals are never rewritten. Visual web search remains unavailable until the async HTTPS adapter, credential-vault integration and hardened remote-thumbnail path are connected to the existing C11 request/response contract. |
| Ka-bon | Records income/expenses, calculates current-month totals against a user budget, and stores recurring-subscription notes with next dates. | Local journal only. No bank linking, payment initiation, automatic subscription cancellation or external account sync. |
| Gloverty | Creates, validates, lists and removes versioned local automation descriptions. | Saved scenarios are unarmed. The DAK event scheduler, gesture source and trusted action dispatcher are not connected; validation does not execute actions. |
| Po | Draws a compass rose for a manual bearing and calculates initial azimuth plus great-circle distance between two entered coordinates. | No GPS permission, location tracking or magnetometer feed. Displayed bearing is manual or calculated, never a sensor reading. |
| Illidia | Maintains a local game executable library, detects missing paths, and launches a user-selected native executable as a separate process after confirmation. | No shell, arguments, elevation or automatic install. Reaper must admit games / launch-local-game; Wine/Proton/DuckBridge and store-library adapters are not connected. |
| Unify | Reads mounted host volumes and maintains a local user-managed device register. | No PCI/USB/Bluetooth enumeration, pairing, driver installation, firmware update or power control. A manual register entry does not mean a physical device is connected. |

## Shared implementation rules

- Each app is built as a distinct native surface in the existing Mora AppWindow; no second shell or duplicated service layer is introduced.
- Local app records use versioned JSON documents beneath QStandardPaths::AppLocalDataLocation/mora.
- Writes use QSaveFile atomic commits. A malformed or unsupported store is reported and left untouched; the app does not silently overwrite it.
- The image viewer bounds thumbnail/preview dimensions, and its actions never overwrite the user's original image.
- Game launching is a separate process action, not a shell command. The selected path is rechecked before launch, the user confirms the exact path, and Reaper's launch-local-game action must approve the operation.
- Qt Multimedia is optional at build time. When unavailable, Cockos reports that its provider is missing instead of presenting synthetic devices.

## Validation

tests/test_mora_app_surfaces.cpp creates all seven widget trees offscreen and rejects unknown app IDs. The native Mora self-test also opens every first-party surface. mora/native/mora_host_policy_checks.rpr covers confirmation, session scope and unknown-command rejection for Illidia.

A strict CMake build and CTest run still needs to be recorded on the feature branch. The local execution environment used for this change could not resolve GitHub for a repository clone, so no local build result is claimed.

## Remaining provider gates

1. Cockos: platform audio routing/control provider, separate from VentuSample.
2. Kavun: consent-gated sanitized-preview adapter, async HTTPS transport, credential vault and remote-thumbnail hardening.
3. Gloverty: durable event scheduler, gesture/event input and capability-bound action dispatcher.
4. Po: optional hardware compass and permission-scoped location provider.
5. Illidia: verified game compatibility adapter for Wine/Proton/DuckBridge and library importers.
6. Unify: host-native PCI/USB/Bluetooth inventory and signed driver lifecycle APIs.

**Maturity:** native local-first v1 surfaces are implemented in source. This is not a claim that the outstanding hardware, network, payment or automation providers are shipped.
