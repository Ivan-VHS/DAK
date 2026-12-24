# DAK Repository Workspace — native Qt 6 application

A native Qt 6 Widgets application for browsing the Ivan-VHS repository portfolio. It is a separate executable and does not replace the DAK desktop shell, mutate repository data, or claim to provide live GitHub, CI, pull-request or release telemetry.

## Implemented

- Native Qt 6 layout with persistent domain navigation, searchable repository cards and a selected-repository inspector.
- Dark and light appearance driven by the canonical design-system/native-application-2026.tokens.json contract.
- Comfortable and compact density, Ctrl+K search focus, keyboard focus styling and adaptive card columns.
- Bundled, versioned catalog for nine Ivan-VHS repositories.
- User-triggered GitHub navigation and clone-URL copying. No Git commands are run.
- Strict catalog validation for schema, bounded size and entry count, safe identifiers, unique IDs, exact repository ownership and HTTPS GitHub URLs.

## Provider boundary

The catalog is a checked-in snapshot, not live GitHub data. This application intentionally does not show fabricated CI runs, pull requests, issue counts, release versions, branch protection state or metrics. The inspector labels the local-only boundary. A live GitHub provider can be added later as a separately tested adapter.

## Build

Requirements: CMake 3.21+, a C++20 compiler and Qt 6.4 Core, Gui and Widgets development packages.

~~~sh
cmake -S desktop-native/repository-workspace -B build/repository-workspace -DBUILD_TESTING=ON
cmake --build build/repository-workspace --parallel
ctest --test-dir build/repository-workspace --output-on-failure
~~~

## Design contract

- Palette: IVHS Triad 22 through the canonical native application token file.
- Shell vocabulary: MORA / BLACKLINE, with compact navigation, restrained surfaces and visible focus.
- Typography: host-installed UI, display, code and data roles with system fallbacks; no remote font requests or bundled font binaries.
- Accessibility: text labels accompany status color, controls retain accessible names, and compact density does not remove labels.

## Tests

The catalog test validates the checked-in nine-entry snapshot and rejects malformed schema, oversized input, non-HTTPS links, duplicate IDs and mismatched repository identities.
