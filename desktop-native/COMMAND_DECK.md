# DAK Native Desktop — Folder Command Deck

**Purpose:** native Qt 6 Widgets desktop shell and its bounded hardware/service integration surface.

**Maturity:** native desktop target and selected host APIs exist. A listed API is not a claim that all devices/providers are available on every host; each result must carry an availability state and source.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Navigate shell and host capabilities | Compute telemetry, driver inventory, gamepads, audio endpoints, audio test/route, ONNX providers, app windows and local shell controls |
| **Center — Context Workbench** | Inspect a selected device/provider or prepare a bounded action | Device identity, provider availability, selected endpoint, sample format, request scope, consent and action preview |
| **Right — Live State, Schema & Execution Log** | Show actual host evidence and authorization result | Source/provider, timestamp, stale/unknown state, capability decision, operator confirmation, native result/error and audit summary |

## Global command palette

- Open with **Ctrl+K** or the **COMMAND** dock item. The palette is a native Qt Widgets dialog, not a WebView.
- Search matches every token against command ID, title, description, category and keywords; prefix matches rank first.
- **Enter** executes the selected result, **Up/Down** moves into the result list, and **Esc** closes the dialog.
- The registry includes all ten shell destinations, local shell and read-only diagnostic actions, validated appearance profiles, and only applications whose native action or launcher is actually available.
- Audio-only utilities and routing controls are intentionally omitted; the dedicated VentuSample workbench remains the sole audio-production exception.
- Manifest command strings are never executed. Application entries use the existing native allowlist and bounded launcher; unavailable applications stay out of the executable result set.
- The shell contract requires at least **50 registered commands**. A native Qt regression test covers 50-entry indexing, multi-token and keyword search, the empty state and Enter activation.

## Capability Index

- **Compute/device telemetry:** query the existing GPU/NPU counters and per-adapter local/shared memory usage where providers report them. Unsupported counters remain unavailable; demo values in the browser preview are not telemetry.
- **Driver inventory:** enumerate only the existing allow-listed device classes and display device identity, description, class, service and driver version.
- **Driver state change:** show availability only when the host policy allows the selected identity and the session is elevated. The operation separately rechecks elevation, identity/class and explicit operator confirmation immediately before SetupAPI.
- **Gamepad input:** read connected controller identity, buttons, triggers and axes.
- **Gamepad vibration:** optional physical output; require a selected connected controller and explicit confirmation.
- **Audio endpoints:** enumerate active endpoints; route supplied PCM or play a test tone only after explicit endpoint selection and confirmation.
- **ONNX inference:** report runtime and execution-provider availability; model execution requires validated model path, input type/shape/size bounds and selected provider.
- **Shell-local actions:** appearance, zoom, focus, workspace and preview preferences remain distinct from OS-wide services that require a native backend.

## Context Workbench

Before an operation, display the exact target, provider, request scope, expected side effect, relevant sample/model bounds and required consent. Read-only queries must be visibly distinct from output-producing operations. Unknown or unsupported provider state must not be shown as zero usage or success.

## Live State, Schema & Execution Log

- **Observed:** values returned by an available host provider, attached to its source and capture time.
- **Derived:** utilization/availability labels calculated from reported samples; show the source values and units.
- **Pending:** any GPU/NPU provider not available on the host, compositor/session service, system-wide power management, authenticated app lifecycle service and missing device backend.
- **Unknown:** stale, unsupported, failed or absent measurements; never fabricate CPU/GPU/RAM/SSD cards.

## Safety and host boundary

Device mutations remain narrow, explicit and reversible where possible. Driver state changes, controller vibration and audio output require explicit operator action; never write MSRs, MMIO, firmware or power-limit registers from a general desktop UI. ONNX provider selection does not itself establish hardware acceleration: the actual selected provider and execution result must be recorded.

## Verification status

The native C++/Qt adapter tests and Windows/Linux desktop workflows are the evidence source. The browser preview in `../desktop/` is a separate surface and may not be labelled as the native desktop or used as proof of live telemetry.

## Mora global command deck

The native Blackline shell exposes a searchable command palette from the top bar and with **Ctrl+K**. It indexes only registered shell destinations, launchable/native application-catalog entries, the four local workspace presets and validated visual profiles.

- **Enter** opens the selected result; **Up/Down** moves through filtered results; **Esc** closes the palette.
- Results are dispatched through existing shell methods: page navigation, `openApplication`, `applyProfile` and workspace activation. Application launch policy remains owned by `ApplicationLauncher` and the native app adapters.
- Search text is treated only as a query. The palette does not evaluate terminal text, scripts, shell commands or arbitrary paths.
- Non-launchable catalogue placeholders are not shown as executable results. Device and system mutations remain behind their existing provider, capability and confirmation boundaries.
- The shell smoke contract requires the global shortcut to be installed. Verify with the native desktop build and offscreen smoke test; this does not claim a kernel-launched desktop session.

Quick verification:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-desktop"
```
