# DAK Mobile OS — security baseline

## Trust chain
- Use the device's hardware-rooted boot chain where available.
- Verify boot images and system partitions with AVB/dm-verity.
- Enforce rollback protection and protect signing keys outside ordinary CI logs/workspaces.
- Do not ship test keys or development-only boot verification settings.

## Kernel and process isolation
- SELinux Enforcing for all DAK services and product processes.
- seccomp filters, unique service identities/UIDs, namespaces and cgroups where supported.
- Least-privilege service access and authenticated, versioned IPC.
- Validate every IPC size, version, identifier, enum and integer range.
- No arbitrary shell, unrestricted file paths, dynamic native library loading or user-controlled privileged command surface.

## Application sandbox
- A package must not run in a permissive shared process.
- Separate app data and identity; broker file, contacts, SMS, camera, microphone, location and network capabilities.
- Fail closed if an isolation primitive is missing or cannot be verified.
- Sandbox capability grants equal the intersection of user approval, DAK policy and requested capabilities.
- Network access is denied by default for suspicious packages; any exception is auditable and revocable.

## User data and local intelligence
- Use platform file-based encryption and hardware-backed key storage where available.
- Keep context rules, audit aggregates, collections and subscription data local by default.
- Audit logs store access categories and counts, not data contents.
- OCR/translation inference stays on-device unless the user explicitly selects an external service.
- Do not treat a notification parser's guess as a financial fact; subscription records require user confirmation.

## Privacy telemetry
Feature opt-outs, false-positive counts and performance metrics may be aggregated locally to improve thresholds. No telemetry upload by default. Any export or upload needs a distinct, explicit user decision and a documented schema.

## Security validation
Require static review, C boundary tests, malformed-input tests, SELinux review, sandbox escape testing, IPC fuzzing, update interruption/rollback tests and target-device audit. A policy-core unit test does not establish platform isolation.
