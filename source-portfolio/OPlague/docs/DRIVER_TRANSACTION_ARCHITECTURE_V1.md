# OPlague device and driver transaction architecture v1

**Status:** partially implemented Windows transaction path; real-device qualification remains outstanding.
**Product owner:** OPlague · **Cross-project policy:** Reaper · **Native request guard:** C11.

## 1. Product model

OPlague is a Windows-first device and driver management workbench. It combines non-mutating evidence collection with a separate, explicitly approved management path. Inspect and Change are distinct operations; inspection does not silently acquire write capabilities.

The desktop process is never elevated automatically. A user must launch OPlague in an elevated Windows session to apply a prepared plan. Inspection remains available without elevation where the operating system allows it.

## 2. Implemented capability surface

| Capability | Current implementation | Platform / limitation |
|---|---|---|
| Device inventory | PnP identity, status, class, Hardware/Compatible IDs, parent, service and current driver properties | Windows |
| Device enable / disable / restart | Exact PnP instance ID via PnPUtil; refreshed state is checked after the command | Windows; critical system classes are blocked for disable/restart |
| Driver package staging | Verified package-local catalog signature, package digest and INF model evidence; PnPUtil /add-driver | Windows; adds to Driver Store without forcing a device binding |
| Driver install / update | One direct-ID target candidate, known current OEM package, exported previous package, PnPUtil /add-driver ... /install, post-state verification | Windows; Windows retains driver ranking and may update other matching devices |
| Unused package removal | Exact oem#.inf only, current users and boot-critical state checked, export first, then PnPUtil /delete-driver | Windows; no /uninstall or /force in normal removal |
| Driver update rollback | Explicit second confirmation, verifies the new package is bound only to the target, removes it and re-adds the exported old INF | Windows; limited to the verified single-device case |
| Audit | Append-only JSONL transaction events under the local OPlague data directory | Local machine |

This is not a driver certification system. INF ID matches are candidate evidence; Windows SetupAPI ranking, OS build constraints, signature policy and runtime stability remain distinct.

## 3. Transaction protocol

Every mutating operation follows:

1. **Target** — exact PnP instance ID or exact published OEM INF name. Wildcards and broad selectors are rejected.
2. **Preflight** — refresh device and Driver Store state; verify package path, type, catalog and signature when applicable; calculate bounded hashes.
3. **Plan** — create an expiring transaction plan with a before-state fingerprint, affected objects, warnings and a random typed confirmation challenge.
4. **Review** — show the exact plan and risk warnings in the UI. The user must confirm the plan and type its challenge.
5. **Authorization** — require an already elevated Windows process; OPlague does not invoke UAC or relaunch itself.
6. **Revalidation** — re-read the selected device/package and compare fingerprints to the plan. A stale target or changed package cancels the action.
7. **Apply** — call a fixed, allowlisted PnPUtil argument vector with shell disabled; no command strings from INF, ZIP, UDRV or user text are executed.
8. **Verify** — query PnP and Driver Store state again. A successful process exit alone is not enough to label a driver update verified.
9. **Audit** — record transaction ID, action, target, package digest, before/after evidence, command result and verification status.
10. **Recover** — offer only an inverse supported by retained evidence; otherwise state that manual recovery is required.

The Python service is in oplague/device_management.py; the desktop panel is in oplague/device_management_ui.py; the request allowlist is in native/oplague_driver_guard.c.

## 4. Windows command boundary

OPlague calls the installed Windows pnputil.exe using argument arrays:

- /enable-device <instance-id>
- /disable-device <instance-id>
- /restart-device <instance-id>
- /add-driver <absolute-inf-path>
- /add-driver <absolute-inf-path> /install
- /export-driver <oem#.inf> <backup-directory>
- /delete-driver <oem#.inf> for an unused package only

OPlague does not pass /force, /reboot, /subdirs or /uninstall in normal user-requested operations. The narrowly scoped driver-update rollback is the only path that invokes /uninstall, after checking that the new package is bound only to the transaction target. Firmware flashing, arbitrary registry writes, service manipulation, raw device IOCTLs and device removal are not part of this release.

PnPUtil /install follows Windows driver ranking; it does not force a lower-ranked driver. The UI warns that Windows may update other devices to which the selected package is a better match. The preflight exact-ID candidate list is evidence, not a substitute for Windows' complete ranking engine.

## 5. Package trust and backup

- The selected input must be a regular .inf file; symbolic links and path traversal are rejected.
- The INF must declare a simple package-local CatalogFile; the catalog must exist and Windows Authenticode must return Valid.
- Package files are hashed with file-count and aggregate-size bounds. The package tree is re-hashed immediately before applying the plan.
- The previous driver must be an identifiable, non-boot-critical oem#.inf for an update.
- Before update/removal, OPlague exports the old package via PnPUtil and checks that the export contains an INF. The export is retained beneath the local transaction directory.
- A valid signature establishes a trust-provider result at inspection time; it does not prove compatibility, quality or safety.

## 6. Deny conditions

OPlague refuses to proceed when the target is ambiguous or stale; a plan has expired or has already been consumed; the typed challenge is wrong; the process is not elevated; the native C11 guard is unavailable or rejects the request; package hashes change; catalog verification fails; the selected driver is boot-critical; a removal target is still bound to a device; or rollback scope is wider than the recorded target.

Critical device classes are blocked from disable/restart or update operations. Display, network and input-class changes are presented with explicit interruption warnings. No auto-elevation, hidden service, network download, package-payload execution or signature-enforcement weakening is performed.

## 7. Rollback limits

A driver update can be automatically rolled back only if:
- the old published package was exported before the change;
- the new package is still bound to exactly one device, the transaction target;
- the backup contains an unambiguous INF; and
- the explicit rollback challenge is supplied.

If the new package is shared, the old backup is missing, the device is inaccessible, or Windows refuses the operation, OPlague reports manual recovery. A device restart is not reversible. Enable/disable have inverse operations but still require a fresh plan and separate confirmation.

The transaction service does not promise recovery from boot failure, all display/network outages or unsupported device states. A restore point is not assumed to exist.

## 8. Verification status

Unit tests cover request validation, exact target selection, plan expiry, typed confirmation, stale-device rejection, admin gating, critical-class denial, removal preflight and native C guard behavior. The Windows desktop workflow compiles the C guard with MSVC and runs the Python suite.

**Not yet established:** end-to-end behavior on physical hardware; every Windows build/vendor combination; every rollback path in disposable VMs; restore after boot failure; or Linux/macOS mutation support. These remain qualification work and must not be represented as complete.

## 9. Future extensions

- Verified export and restore for individual device states where Windows provides a supported API.
- Broader driver ranking evidence before multi-device install.
- Recovery workflows tested in disposable VMs.
- A Windows-native broker only if a future requirement needs privilege separation beyond explicit elevated desktop sessions.
- Separate Linux package-manager backend; do not reuse Windows Driver Store assumptions.
