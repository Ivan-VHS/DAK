# Background updates — Ivan-VHS ecosystem

## Product promise

Routine maintenance should not demand the user's attention. The updater may check quietly, download in the background and stage a verified package while the application is idle. It must not conceal its presence, erase user control, restart an active application, reboot the system, or silently perform destructive data migrations.

Silent means no routine pop-ups and no maintenance chores. It does not mean covert installation, hidden persistence, telemetry, or bypassing consent.

## Existing delivery plane

DAK already owns the ecosystem delivery plane: immutable OCI delivery bundles and SHA-256 inventories; Cosign signatures and GitHub Actions provenance; nightly, beta, stable and research channels; three HTTPS mirrors and read-after-write verification when provisioned; per-version feeds and an operator-controlled channel rollback path.

The feed is a locator, not a trust root. A client must verify the referenced OCI digest, Cosign signature and build provenance for the expected repository/workflow before it reads or activates a payload. HTTPS or a SHA-256 checksum alone does not establish publisher authenticity.

## Runtime sequence

1. Check the configured channel on a jittered schedule (24 hours by default).
2. Defer checks/downloads on metered connections or battery-saver mode when appropriate.
3. Read the channel feed and compare its version with the installed version.
4. Verify repository identity, signed OCI digest, build provenance and SHA-256 inventory. Fail closed on any mismatch.
5. Download to a temporary location and stage atomically; never execute instructions fetched from a feed.
6. Wait for a safe boundary: next app launch, clean process exit, or an inactive OS slot.
7. Run a bounded health check. Keep the previous known-good version and roll back automatically if activation fails.

## Consent boundaries

- Never force an application restart or system reboot.
- Ask before privilege escalation, driver/firmware changes, destructive migrations, or rebooting into an OS slot.
- Preserve local workspaces, project files, presets, samples, databases and configuration.
- Back up data before schema changes. Never silently destroy or downgrade user data during rollback.
- Make pause, defer, channel selection, disable, update history and release notes available.
- Routine checks/downloads need no pop-up. Security failures and pending actions remain inspectable.
- Telemetry and crash uploads remain disabled unless the user explicitly opts in.

## Rollout and maturity

Each repository's distribution/background-update-profile.v1.json records the intended behavior and current integration status. A policy profile is not proof of a functioning client. Projects marked not-yet-integrated still require a native client adapter and runtime tests before silent installation can be enabled.

Kaskad uses immutable research snapshots with explicit version selection. KUNGEN is a documentation/practice repository and has no application updater.
