# OPlague managed device and driver lifecycle v2

**Status:** implemented Windows CLI operation boundary; Windows VM qualification pending.  
**Policy owner:** Reaper · **Evidence and operator workflow:** OPlague · **OS-native implementation:** Windows PnPUtil adapter

## 1. Product contract

OPlague is not restricted to observation. It provides device inventory, driver/package evidence, transaction previews, and explicit device/driver lifecycle operations. Observation and mutation remain separate effects: scanning a file never installs it, a match never authorizes a change, and the UI never receives ambient elevation.

The current shipped operation boundary is \`oplague/driver_operations.py\`, exposed through \`tools/oplague_cli.py\`.

## 2. Implemented Windows operations

| Operation | Entry point | Scope |
|---|---|---|
| Install a reviewed driver INF | \`oplague driver apply PLAN --backup-dir DIR --confirm PHRASE\` | One device with a direct Hardware ID match |
| Update an installed package | Same \`driver apply\` command with an update plan | Previous package must be exportable before applying |
| Enable one PnP device | \`oplague driver device enable INSTANCE --confirm PHRASE\` | Exact device instance |
| Disable one PnP device | \`oplague driver device disable INSTANCE --confirm PHRASE\` | Exact device instance |
| Restart one PnP device | \`oplague driver device restart INSTANCE --confirm PHRASE\` | Exact device instance |
| Remove one PnP device instance | \`oplague driver device remove INSTANCE --confirm PHRASE\` | Exact device instance; does not delete its driver package |

Required confirmation: \`APPLY OPLAGUE DRIVER CHANGE\`. The native backend is Windows-only and requires an elevated administrator session. Linux/macOS inspection remains supported where providers exist; Windows device operations are not emulated on other platforms.

## 3. Apply protocol

1. The operator selects one device and one local package.
2. The plan contains the exact instance ID, package-tree SHA-256, INF path, direct ID match, signature/audit evidence, and inventory revision.
3. The executor validates the plan digest and refuses blocked, stale, malformed or tampered plans.
4. It re-hashes the complete package tree, parses the selected INF again, and requires a direct Hardware ID match that appears in both the live PnP inventory and the current INF.
5. The package catalogue signature is independently verified by Windows Authenticode. Unknown, invalid or unstable signature results block the operation.
6. It enumerates all devices matched by the INF and refuses a package that affects zero, multiple or different devices. This is required because PnPUtil's install action can apply to matching devices rather than accepting a single instance ID.
7. An elevated session and exact operator confirmation are required.
8. For an update, the previously installed published INF is exported before the new package is applied. A missing/failed backup blocks the update.
9. The package is applied with an argument vector and \`shell=False\`; no downloaded script or installer payload is executed by OPlague.
10. The exact target is queried again. The transaction commits only when the device is healthy and the expected driver version is observed.
11. When post-install verification fails and a prior package was exported, OPlague attempts to restore that package. The outcome is reported as \`rolled_back\` or \`recovery_required\`; it never claims a rollback succeeded without the platform adapter reporting success.

The journal records transaction ID, timestamp, operation, target, state, result detail and recovery path. Backups and journal files are retained for operator-controlled recovery.

## 4. PnP device operations

The device command accepts only \`enable\`, \`disable\`, \`restart\` and \`remove\`. It validates the exact current PnP instance, checks elevation and confirmation, calls a fixed PnPUtil argument vector, and verifies the observed state.

Removing a device instance is not the same as uninstalling its driver package. Automatic Driver Store cleanup and package deletion are not implemented by this operation path. Firmware flashing, arbitrary registry edits, forced driver deletion and firmware protection changes are outside this scope.

## 5. Failure and recovery semantics

- Failure before the platform call: no device/driver mutation is attempted.
- Backup failure during update: operation stops before apply.
- Apply failure: the error and partial platform output are journaled.
- Verification failure with backup: a rollback attempt is made and its returned result is recorded.
- Rollback failure: transaction ends in \`recovery_required\` with a retained export path.
- Device-state operation whose requested state is not observed: transaction ends in a failure/recovery-required event; the command does not report success.
- A power loss, OS crash, offline device or platform-driver bug can exceed the guarantees of a user-mode recovery attempt. Windows VM qualification is required before claiming production recovery certification.

## 6. Platform and security boundary

Windows uses the documented PnPUtil operations for package installation/export and device enable/disable/restart/removal. The process never uses shell command concatenation, wildcard device IDs, or force options. The backend fails closed on unsupported platforms.

OPlague does not disable Secure Boot, driver-signature enforcement or HVCI. A matching Hardware ID is evidence, not certification. A valid package signature establishes signer integrity evidence, not compatibility or safety.

## 7. Tests and release gates

Portable fake-backend tests cover:
- exact confirmation and elevation;
- changed package digest and tampered plan;
- direct Hardware ID match requirements;
- exact affected-device scope;
- successful commit after post-install verification;
- rollback attempt after failed post-install verification;
- exact device-instance lifecycle calls.

Run:

~~~sh
python -m unittest tests.test_driver_operations tests.test_dry_run tests.test_pnp_inventory -v
python -m unittest discover -s tests -v
~~~

Release qualification still requires disposable Windows VMs with trusted driver packages. Exercise successful install/update, backup failure, failed post-install verification, rollback success/failure, PnP enable/disable/restart/remove, interrupted transactions and reboot recovery. Do not mark those platform scenarios passed from a fake backend or from a non-Windows host.
