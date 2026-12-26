# Mora Pulse

Mora Pulse is a native Qt Widgets panel embedded at the top of the Blackline Control page. A compact, always-visible status beacon also appears in the Mora top bar on every page; activating it opens System Control.

## What it reports

The first slice is deliberately read-only and uses host APIs already available to the desktop process:

- Host product name from QSysInfo.
- CPU architecture and logical-thread count from QSysInfo and QThread.
- Root-volume capacity, available bytes and usage percentage from QStorageInfo.
- Primary display geometry and display count from QGuiApplication and QScreen.

A refresh occurs on demand and every 15 seconds while the panel is alive. The panel does not invoke shell commands, change power or driver state, write to devices, or run repository tools.

## Signals and thresholds

- STABLE: root-volume usage is below 90%.
- ATTENTION: root-volume usage is at least 90%.
- CRITICAL: root-volume usage is at least 95%.
- LIMITED: the host did not provide a valid root-volume sample.

The explanation always identifies the measured signal. CPU topology is not represented as CPU utilization. Missing storage data is reported as unavailable rather than estimated.

## Boundary

This panel observes the host operating system running the Qt desktop process. It does not claim that the DAK kernel compositor, kernel telemetry, or a kernel-owned desktop session is active. A future DAK telemetry provider must be versioned and connected separately before kernel metrics can be shown.

## Verification

Run these commands from the repository root:

    cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/dak-desktop-native --target dak-desktop dak-system-pulse-tests --parallel
    ctest --test-dir build/dak-desktop-native --output-on-failure -R native-system-pulse
