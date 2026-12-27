# Pytyliki — DAK Desktop integration

**Status:** specified, not activated.  
**Purpose:** optional registration of the native Pytyliki Windows workstation in the DAK host desktop.

The manifest records an application entry point and its maturity. It does not create a process broker, install Pytyliki or grant hardware permissions.

## Manifest contract

`manifest.json` follows the DAK host-desktop application manifest v1.0.0 contract and points to the Windows Release GUI executable. Pytyliki remains a native C11 workstation; this declaration does not wrap the CLI, change processor APIs or add a web runtime.

The registration remains `maturity_status: specified` and `verification_status: not_run`. The browser reference preview cannot start native processes. The Qt 6 host-native DAK shell can create top-level host windows, but does not execute manifest command strings; a validated native application process broker is not yet connected.

## Build and verify the application

From a Windows developer environment:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

The GUI entry point is `build/Release/pytyliki-gui.exe`. The GUI target is Windows-only; portable CLI/core builds remain independent.

## Security boundary

A future DAK native application broker must validate the manifest and executable path beneath the trusted Pytyliki installation root, avoid shell execution and require explicit operator approval before launch. Processor inventory and analysis remain owned by Pytyliki.

This manifest does not grant hardware permissions or enable automatic launch. Verify the referenced DAK manifest schema and native broker contract before changing its maturity status.

## Mora window profile

See [window-profile.v1.json](window-profile.v1.json). Mora supplies the global desktop chrome and task switching; the Pytyliki window remains a focused **Observe → Measure → Explain** workstation. Its context area exposes the selected processor, workload bounds, TRACE provenance and integrity state; actions such as running a benchmark or exporting a report remain explicit. The profile does not add telemetry polling, privileged hardware writes or a second application dock. It is declarative metadata and remains **specified, not activated**.
