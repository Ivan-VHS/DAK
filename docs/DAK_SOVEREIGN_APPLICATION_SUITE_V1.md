# DAK Sovereign Application Suite v1

**Owner:** DAK / Mora  
**Surface:** native Qt 6 host desktop applications  
**Status:** native host workbenches integrated into the Mora application catalogue; privileged OS providers remain separately gated.

## Purpose

The Sovereign Suite adds ten first-party native application surfaces to the existing Mora desktop. It extends the canonical `mora/apps.json` registry and the existing Qt `ApplicationCatalog` / `NativeApps` dispatch path. It does not add a second desktop shell, browser runtime, application manager or kernel ABI.

All ten applications share the same compact black / white / yellow window treatment in `desktop-native/src/sovereign_apps.cpp`. Existing providers are reused where they are already implemented. Every surface states when a hardware or security provider is unavailable rather than filling gaps with simulated values.

## Application matrix

| Application | Implemented host behavior | Explicit boundary |
|---|---|---|
| Sovereign Monitor | Opens the existing DAK native hardware-monitor provider and displays its host telemetry. | Not every CPU core exposes temperature or AVX counters. Missing metrics remain unavailable; host telemetry is not DAK-kernel telemetry. |
| Noi Studio | Maintains a user-selected local media list with file metadata and opens a selected file through the operating-system media association. | No internal HDR/4K decoder, NVDEC zero-copy pipeline, editor timeline, codec inspector or colour-science pipeline is claimed. The upstream Noi repository is not modified. |
| Manifest Keeper | Builds a bounded directory manifest containing sorted relative paths, byte sizes and streamed SHA-256 hashes; verifies those entries against a selected directory. | This is a local integrity manifest, not a signed CRI attestation, immutable root of trust or proof against an attacker who can replace both files and manifest. Symlink entries are excluded. Limits: 10,000 files, 2 GiB total data and 16 MiB manifest. |
| Epoch Switcher | Uses the existing Chrono Vault API for individual-file snapshots, digest-checked restore and an automatic recovery snapshot before replacement. | This is not a volume snapshot, temporal filesystem, mounted historical epoch or whole-OS rollback. Restore is restricted to the exact original file path recorded by Chrono Vault. |
| Power Architect | Saves named Idle / DSP / Render preferences and workload policy locally through QSettings. | No voltage, clock, CPU governor, GPU power limit, thermal policy or kernel scheduler control is performed. |
| Shield Commander | Creates and revokes local application/model trust-pact preference records. | These records do not yet drive NSS runtime enforcement and do not block actual GPU/NPU access, network traffic or model execution. |
| Driver Forge | Creates a bounded `.udrv.json` descriptor for a selected payload, including ABI, architecture, bus, role and streamed SHA-256 digest. | The descriptor is unsigned and activation is disabled. No private-key signing, package installation, kernel admission, driver mapping or driver execution is performed. |
| Reaper IDE | Opens and saves bounded `.rpr` files and invokes the local Reaper reference runtime with `python -m reaper --check <file>`. | The check is static parsing/type analysis. It does not execute source or compile code into the kernel. It requires the federated `projects/reaper` source and a Python runtime. |
| Inventory Scout | Refreshes a read-only table from DAK's existing `dak::hardware::list_manageable_drivers()` provider. | Coverage is limited to devices returned by the supported host adapter/allowlist. It is not a complete PCIe, USB, I2C or firmware inventory, and it does not create a hardware-bound identity key. |
| Shell of Sovereignty | Offers `help`, `status`, `apps`, `clear` and `open <app-id>` for the Sovereign Suite. | No cmd, PowerShell, Bash, arbitrary process launch, voice input or privileged command execution is enabled. |

## Integration graph

```text
mora/apps.json
    │
    ▼
ApplicationCatalog::addBuiltIns()
    │  nativeActionFor() — explicit allow-list
    ▼
NativeApps::open()
    │
    ▼
SovereignApps::open()
    ├── existing native hardware-monitor provider
    ├── existing ChronoVault file snapshot provider
    ├── existing supported host-device inventory provider
    └── bounded local Qt workbenches
```

Mora remains the single desktop and session centre. The new entries use the existing native app catalogue and launcher; they do not create a new shell identity or change the DABI64, syscall, driver ABI or kernel process contracts.

The current window helper is a shared presentation layer for this suite, not a claim that the full SUIF renderer is complete. Likewise, these panels do not claim an end-to-end NSS/CRI/IPC service binding. Existing DAK providers are called directly where supported; local preference records remain local preferences until their policy providers are connected.

## Security and data handling

- No app sends data to a remote service or introduces telemetry collection.
- Files are selected by the user. Manifest hashing and Reaper checking use bounded, explicit paths.
- Atomic writes use `QSaveFile` where the app creates local metadata or source files.
- No shell interpreter is used for Reaper checks; executable and arguments are passed separately to `QProcess`.
- Driver payloads remain inert files. The generated descriptor declares `unsigned` trust and `activation: disabled`.
- Hardware inventory and monitoring are read-only surfaces. Unsupported sensors and unavailable providers remain unknown.
- Privileged driver, power, firewall, system snapshot and kernel actions remain unavailable until their enforcing providers and capability paths are implemented and tested.

## Build and test

Requirements: CMake 3.21+, a C++20 compiler and Qt 6.4 components Core, Gui, Widgets and Concurrent.

```sh
cmake -S desktop-native -B build/sovereign-desktop -DBUILD_TESTING=ON
cmake --build build/sovereign-desktop --config Release
ctest --test-dir build/sovereign-desktop -C Release --output-on-failure
```

The native application catalogue test checks that all ten Sovereign IDs are present, launchable and mapped to their explicit native action. The test does not claim hardware qualification or a DAK ring-3 application runtime.

## Maturity

The suite is integrated as native Qt host workbenches. It is not yet a set of independently scheduled DAK user processes. Native process isolation, kernel-enforced capabilities, a complete service IPC runtime, signed CRI trust roots, filesystem snapshots and privileged device/power providers remain separate platform milestones. A successful host build is not evidence that these kernel services are complete.
