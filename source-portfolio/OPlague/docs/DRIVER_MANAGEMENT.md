# Driver Vault and device lifecycle management

OPlague now combines device/package evidence with a separate, explicitly approved Windows management path. Inspection remains non-mutating; device or Driver Store changes are performed only by the transaction service described in DRIVER_TRANSACTION_ARCHITECTURE_V1.md.

## 1. Driver Vault and provenance

Keep the original package and its evidence together: import source, source URL/path, acquisition time, SHA-256, provider, version, class, Hardware IDs, Compatible IDs, target OS, dependencies and catalog signature status. A filename is not proof of provider or version.

The current transaction path accepts a regular .inf file from an extracted package directory. It requires a package-local catalog file and a Windows trust-provider signature result of Valid. The package tree is size-bounded, hashed, and re-hashed immediately before applying the plan. EXE installer payloads are never launched by the inspector.

## 2. Device lifecycle actions

The desktop management panel supports:
- enable one selected PnP device;
- disable one selected PnP device;
- restart one selected PnP device.

Each action targets an exact PnP instance ID and uses PnPUtil through a fixed argument vector. No wildcard, bulk action, raw command string or automatic elevation is allowed. Disabling/restarting critical system device classes is blocked. Display, network and input devices produce interruption warnings.

## 3. Driver Store lifecycle

Supported actions:
- **Stage:** add a signed package to Driver Store without forcing a device binding.
- **Install/update:** prepare only when OPlague finds exactly one direct-ID candidate and can identify the current non-boot-critical OEM driver package. Export that previous package before applying the update.
- **Remove:** delete only an exact oem#.inf package that is not boot-critical and has no current device bindings. Export it first. Normal removal never uses /uninstall or /force.

Windows retains responsibility for driver ranking. PnPUtil /install may update other devices for which Windows ranks the selected package as a better match; the UI discloses this before approval. OPlague's candidate list is not a full reproduction of SetupAPI ranking.

## 4. Trust and compatibility

- Validate INF metadata and model IDs without evaluating INF directives.
- Verify the package-local catalog with Windows Authenticode.
- Keep hash integrity, publisher trust, architecture, device-ID match, OS support and runtime health as separate facts.
- An exact Hardware ID match is a candidate, not a compatibility certification.
- Do not disable signature enforcement to install a package.
- Do not treat a local self-signed certificate as WHQL or trusted publisher evidence.

## 5. Transaction approval and audit

Every mutation uses an expiring plan containing the exact target, package digest, before-state fingerprint, warnings, affected objects and a one-time typed confirmation phrase. Apply requires an already elevated Windows session. OPlague does not silently prompt for credentials or relaunch with administrator privileges.

Before applying, the service re-reads the target and verifies it has not changed. After the operation it collects state again and writes a local JSONL audit record. If the state differs from the plan, the operation is rejected before issuing the command.

## 6. Backup and rollback

Driver update/removal exports the previous package before the change. An update can be rolled back only when the newly selected package is bound to the target device alone and the old package export is unambiguous. Rollback requires its own typed confirmation.

If a package is shared, a backup cannot be verified, a device is offline, or Windows rejects the inverse action, OPlague reports that manual recovery is required. It does not promise recovery from boot failures or every hardware state. Restart has no inverse operation.

## 7. Explicit non-goals for this release

No firmware flashing, BIOS/UEFI updates, forced removal of active drivers, arbitrary registry editing, service manipulation, raw device IOCTL, device deletion, silent background services, package payload execution, or third-party driver downloads. Those features require independent platform contracts and recovery qualification.

## 8. Lifecycle states

Discovered → PackageVerified → CompatibilityReviewed → PlanPrepared → AwaitingConfirmation → Applying → Verifying → Completed.

Failure paths: Rejected, Failed, VerificationRequired, RollbackRequired, RolledBack or ManualRecoveryRequired. Each state transition must be backed by a transaction event, not inferred from a command exit code alone.
