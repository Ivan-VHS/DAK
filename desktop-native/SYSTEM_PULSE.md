# Mora System Pulse

System Pulse is the read-only system-integrity overview in the native Blackline shell.
Open it from **СОСТОЯНИЕ ОС / PULSE** in the sidebar or from the home-page system summary.

## What it reports

- The active Qt 6 host session and host operating-system identity.
- The already validated native application catalog and its native-action / process-launcher counts.
- Root-volume availability and primary-display details from Qt host providers.
- Presence of selected boot, kernel, DABI64, compositor and service source artifacts under the selected DAK root.
- Explicit provider gaps for network, wireless and power controls.

## Evidence vocabulary

- **ACTIVE / CONNECTED** means the named host-side surface or provider is currently available to this Qt process.
- **LOADED** means the native app catalog passed the existing startup validation.
- **SOURCE FOUND** means a tracked source file or directory exists. It does not mean the code has built, booted, or passed hardware qualification.
- **NOT IN PACKAGE** means that the optional source artifact is absent from the selected root; it is not automatically treated as a runtime failure.
- **NOT CONNECTED / HOST-DEPENDENT** records an unavailable or host-only provider instead of displaying invented telemetry.

The page deliberately does not produce a readiness percentage. Kernel boot, compositor attachment, driver activation, network telemetry and package-service health require their own runtime providers and test evidence.

## Verification

The existing native-desktop-smoke test constructs the Blackline shell and checks the System Pulse page as part of the shell contract. The snapshot is read-only and does not modify host devices, services, mounts, packages or firmware.
