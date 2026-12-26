# Mora Nexus v1

## Purpose

Mora Nexus is the unified system surface inside the native Mora desktop. It brings the local DAK component catalogue, the pinned upstream project federation, and observed host signals into one navigation path. It is an integration and evidence surface, not a claim that every catalogue entry is already running in the kernel.

## Entry point

Open **Mora Native Desktop → CONTROL → Mora System Map**.

The CONTROL page contains:
- the system component map and maturity filters;
- the eight upstream source repositories and their exact pinned commits;
- Mora Pulse, which samples facts exposed by the host Qt process;
- the MoonTreach projection, which maps the Pulse observation into the existing 13-component system model.

The top-bar Pulse indicator opens the same CONTROL page. The surface is native Qt 6 Widgets; it does not depend on a browser view or a local HTTP server.

## Project federation

The source registry remains `federation/repositories.v4.json`. Mora Nexus reads the curated projection in `control-center/catalog.json` so the system map can show the eight projects:

| Project | Responsibility |
|---|---|
| Pytyliki | Processor and host inventory |
| Reaper | Language, compiler and toolchain |
| OPlague | Device and driver evidence |
| VentuSample | Audio and DSP |
| Kaskad | Mathematical research |
| SAM | Safe GitHub automation |
| Potreby | Fighting game |
| DIND | AI film and animation work orders |

Each project entry carries its owner, repository name, default branch, pinned commit and Git object format. The remote action opens the exact pinned commit on GitHub. Local opening is deliberately disabled until the source tree is verified inside the current DAK checkout.

The registry currently records materialization intent, but Mora Nexus does not treat that record alone as proof that the files are present. The integration branch must pass an actual source-tree/materialization audit before local-source access or automatic builds can be enabled.

## Evidence semantics

Mora Pulse samples host facts available through Qt:
- host product and CPU architecture/thread topology;
- root-volume capacity and usage;
- primary display geometry.

It does not report CPU utilization, kernel telemetry, GPU utilization, driver health or a kernel-launched desktop session. Missing measurements remain unavailable.

The MoonTreach bridge has 13 dependency nodes. The current Pulse provider supplies evidence only for the host root-volume storage node. All other nodes remain `unknown` until their own authoritative runtime providers are connected. Storage thresholds are observed signals, not predicted failure probabilities. Suggestions do not delete files or write to an external backlog.

The System Map's `primary`, `host`, `partial`, `docs` and `tool` labels describe catalogue maturity. They are not live health states.

## Build and verification

From the repository root:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop dak-control-center-tests dak-system-pulse-tests dak-moontreach-pulse-bridge-tests --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-control-center-maturity-filter|native-system-pulse|native-moontreach-pulse-bridge|native-desktop-smoke"
```

The tests cover the catalogue and all maturity filters, eight pinned upstream projects and remote-only navigation, native host sampling, and the MoonTreach projection's evidence boundaries.

## Next integration gates

1. Verify all eight upstream source trees against their pinned commits and materialization receipts.
2. Connect dedicated kernel, network, GPU, security and runtime providers before changing their states from `unknown` or `unavailable`.
3. Build each upstream project only through an explicit, reviewed per-project integration contract; never auto-build or auto-execute imported source.
4. Keep the native Mora surface, the source registry and MoonTreach schemas versioned together.
