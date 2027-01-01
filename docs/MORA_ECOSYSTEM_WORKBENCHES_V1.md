# Mora ecosystem workbench map

Mora is Duck's desktop and session shell. It presents peer projects through explicit, panel-only descriptors; it does not absorb their domain logic or silently execute imported code.

## Current peer workbenches

| Repository | Mora role | Duck source path | Boundary |
|---|---|---|---|
| Reaper | Language, compiler and developer toolchain | `ecosystem/Reaper` | User-space compiler/runtime; DABI64 remains Duck-owned |
| Pytyliki | Processor, bounded-compute and host-evidence tools | `ecosystem/Pytyliki` | Read-only host inspection; CPU-only Software GPU fallback |
| OPlague | Device, driver-package and GPU evidence | `ecosystem/OPlague` | Read-only by default; no automatic driver or firmware changes |
| VentuSample | Sample generation and audio workstation | `ecosystem/VentuSample` | Offline-first audio/DSP; Duck owns privileged device access |
| Kaskad | K3 mathematical research atlas | `ecosystem/Kaskad` | Research and evidence panel; finite computation is not proof |
| SAM | Repository governance and merge-queue workbench | `ecosystem-snapshots/SAM` | Request-only GitHub integration; branch protections remain authoritative |
| Potreby | Fighting-game application and content pipeline | `ecosystem-snapshots/Potreby` | Unprivileged user-space game; renderer/animation maturity stays explicit |
| DIND | AI animation, video and film production workbench | `ecosystem-snapshots/DIND` | Reaper planning plus explicitly approved host inference/rendering |

Exact source pins and ownership contracts live in the [Duck ecosystem registry](../.architecture/duck-ecosystem.v1.json). Complete checkout details are in [REPO_MAP.md](REPO_MAP.md).

## Presentation and execution contract

- All entries in `federation/mora-external-workbenches.v1.json` are panel-only and carry the exact upstream source commit.
- Remote content loading, automatic build, external-process launch and automatic execution are disabled.
- Native launch requires a separate locally trusted adapter, an allow-list, path validation under the trusted checkout, a fixed argument vector, user confirmation and target-specific tests.
- Each project's own repository remains authoritative for its source, validation, data, runtime and lifecycle.
- The existing `federation/mora-workbenches.v1.json` describes DAK-owned `projects/` overlays; it is not a second copy of the upstream source checkouts.

## Security and maturity

A source pin or panel descriptor is not proof of a running service. A passing host test is not proof of booted-kernel enforcement. Device, driver, audio, game, AI and media capabilities are exposed only after their actual providers and target-specific checks are present.

## Validation

Run `python tools/validate_duck_ecosystem.py` from the Duck repository root. The check compares the source registries, Mora workbench registry, `.gitmodules`, original commit pins, Git submodule object IDs and SHA-256 import receipts.
