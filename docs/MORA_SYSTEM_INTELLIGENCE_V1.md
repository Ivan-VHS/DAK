# Mora System Intelligence v1

## Purpose

Mora System Intelligence is the native entry point for understanding how the operating-system product is assembled. It connects the existing component catalogue to the native desktop's CONTROL page instead of introducing a second registry or an unrelated dashboard.

## Native integration

- The Mora BLACKLINE **CONTROL** page opens the System Map as a native Qt 6 Widgets window.
- The window reads `control-center/catalog.json`, validates the schema and repository identity, and displays the existing component groups.
- The overview reports catalogue layers and entries, with separate counts for primary, host-side and partial components.
- Search, layer selection and maturity filters operate on the same catalogue.
- Local component opening retains the C11 repository-path policy and canonical-path containment check.

## Maturity vocabulary

| Status | Meaning |
|---|---|
| `primary` | Primary source or integration point in this repository |
| `host` | Host-side application or integration surface |
| `partial` | Work exists but the capability is incomplete |
| `docs` | Documentation or architecture reference |
| `tool` | Development, build or verification utility |

These are catalogue classifications, not runtime-health signals. A host application is not a kernel-launched desktop session, and the presence of a source path does not imply that a device provider, driver, service or hardware path is connected.

## Verification

The `native-control-center-maturity-filter` CTest target loads the real catalogue, verifies the overview and exercises every maturity filter against the catalogue's expected counts. Run it with:

```sh
cmake -S desktop-native -B build/desktop -DBUILD_TESTING=ON
cmake --build build/desktop --target dak-control-center-tests dak-desktop
QT_QPA_PLATFORM=offscreen ctest --test-dir build/desktop --output-on-failure -R native-control-center-maturity-filter
```
