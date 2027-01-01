# Mobile Platform Profile v1

## Product boundary

OPlague is a read-only device and driver evidence workbench. A mobile companion should be an evidence viewer and offline report inspector—not a driver updater, installer, repair utility or privileged device-control surface.

## Verified implementation baseline

- The current application is a native desktop Slint/Python/Rust workbench with cross-platform offline package and report inspection.
- Live Plug-and-Play inventory is Windows-only.
- The UI currently uses a desktop-sized window and does not constitute a responsive mobile interface.
- No Android/iOS application target or mobile binary artifact is present.
- Existing source preview is not a mobile release.

## Mobile scope

1. Import reports only through user-selected document providers / scoped URIs.
2. Verify report schema, hashes, bounds and provenance before rendering.
3. Present unknown, stale, unsupported and unavailable telemetry explicitly.
4. Provide responsive device/package evidence cards, candidate-match explanations and exportable review notes.
5. Keep all package parsers bounded; imported files remain untrusted.
6. Do not expose driver installation, removal, enabling, loading, firmware changes, arbitrary command execution or root/admin actions.
7. Keep hardware inventory unavailable on platforms without the required supported provider.

## Build and release gates

- First: extract a framework-neutral read-only evidence model and portable C ABI where useful.
- Then: build the mobile viewer against static fixtures and user-selected report files.
- Candidate: Android/iOS parser tests, malicious-file resource limits, schema migration and accessibility checks.
- Release: signed packages, dependency inventory, provenance, privacy review and explicit unsupported-capability matrix.

## Not claimed

A mobile report viewer cannot certify driver compatibility or guarantee that a package is safe. The app must remain an inspection and evidence tool.
