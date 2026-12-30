# Duck — experimental x86-64 operating system architecture

> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md) · [Control Center](control-center/index.html)


<p align="center"><strong>A native operating-system project with a focused desktop and system-tooling ecosystem.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

![Duck — project visual preview](docs/uiux/hero.svg)
## Repository map

> **Design convergence:** [IVHS Visual Convergence 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PORTFOLIO_DESIGN_CONVERGENCE_2027.md) · [Product naming](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md) · **Shared identity:** [DuckID](projects/duckid/README.md)

- On-demand user-space capability completion: resolve, verify and activate missing or partial actions during a live session, with explicit authority checks and rollback.
- Boot, kernel, memory, and system-service foundations.
- Native interfaces and versioned platform contracts.
- Mora desktop shell and application surfaces.
- Mora Pulse: bounded C11 resource-health and service-heartbeat aggregation for the System Monitor.
- Eight complete upstream source trees materialized as ordinary tracked files directly in DAK, including hidden tracked modules, CI workflows, tests, documentation and assets.


## DAK Boot & Deploy

Profile-aware distribution tooling for **DAK** and **DAK Anthem**. Version 1 provides host detection, hardware-profile planning, signed-release download verification and SHA-256 checks. Raw media writing, operating-system installation and firmware flashing remain disabled until a target has a qualified adapter and tested recovery path. The release path remains gated until the publisher Ed25519 key is provisioned and a matching signed artifact is published; the current catalog does not make a device installable by itself.

```sh
pip install -e ".[deploy-security]"
dak-deploy host
dak-deploy profiles
dak-deploy plan --product dak --target pc-uefi-x86_64 --json
dak-deploy selftest
```

See [DAK Boot & Deploy v1](docs/DAK_BOOT_DEPLOY_V1.md) for target boundaries and the signed release-manifest contract.

## System surfaces

| Layer | Current scope | Boundary |
|---|---|---|
| x86_64 boot path | Limine handoff, Boot Info validation, early frame allocation, bounded boot audit journal and capability-ledger initialization | Experimental early boot; volatile single-writer audit only; no process or syscall authority enforcement |
| Native contracts | Boot metadata, memory invariants, descriptor tables, capability ledger, event journal and related C APIs | Tested libraries are not a complete kernel service |
| MORA host desktop | Native Qt 6 desktop/workbench | Runs under the host OS, not as the Duck kernel compositor |
| Browser desktop | Local web shell and application panels | Does not boot the kernel or execute privileged operations |
| DAK ANTHEM mobile OS | Native policy/core under mobile-os/; AOSP/GKI/Treble device-port baseline | No reference phone, bootable image, HAL integration or physical-device qualification yet |
| DAK ANTHEM companion | Touch-first PWA and Android companion under mobile-dak/ | PWA/APK surfaces are not a mobile OS image or privileged system session |
| DuckID identity platform | Independent local Duck profile and loopback OIDC authority, per-app SSO/PKCE, Ed25519/JWKS signing, rotating sessions, GitHub App/OAuth and generic external OIDC federation | Host-side identity service; does not replace OS account authentication or create a public identity service |
| Reaper policy | Versioned reference contracts for system policy | Reference-runtime contracts are not native kernel enforcement |

## Canonical product identity

The operating system's only product name is **DAK**. See [DAK Product Identity v1](docs/DAK_PRODUCT_IDENTITY_V1.md) for the boot identity contract and staged migration of legacy technical identifiers. The cross-platform hardware profiles and shared-core ownership are defined in [Unified Desktop and Mobile Platform v1](docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md).

## One OS, multiple hardware profiles

The desktop and phone builds share one DAK product identity, canonical C11 system core, capability contracts, application catalogue and Mora interaction model. Their boot and hardware adapters are platform-specific.

~~~text
                         DAK
                          |
             +------------+-------------+
             |                          |
             v                          v
        PC profile                  Phone profile
        x86-64                       ARM64
        boot/ + kernel/              AOSP + Linux GKI
             |                          |
             v                          v
        PC kernel path              Android platform
        Stage 1 verified             device port pending
             |                          |
             v                          v
        Qt Mora adapter              Compose / JNI
             |                          |
             +-------------+------------+
                           |
                           v
                 mobile-os/native
               shared C11 policy/runtime
                capability + AnthemBus
                           |
                           v
                shared app/session rules
                  and Mora design system
~~~

The active PC image still stops before native userland; the phone target still needs a reference device and a qualified DAK platform image. The Qt shell and Android APK are host/platform applications, not proof of a completed kernel session or phone ROM. See [Unified Desktop and Mobile Platform v1](docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md) and [ADR-0004](docs/adr/0004-unified-desktop-mobile-platform.md).

## Run the browser desktop

**Requirement:** Python 3.

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Open [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Stop the server with Ctrl+C.

The browser shell includes the application catalogue, panels, appearance settings and command palette. The optional local newsroom service can be started separately:

See [Repository federation](docs/REPOSITORY_FEDERATION.md) for the eight upstream projects, their object formats, source locations, licenses and integration boundaries.

The [Polyglot Platform ABI v2](polyglot/README.md) adds a bounded C ABI and language ownership matrix for C/C++, Rust, C#, Python, TypeScript and Lua. See the [implementation and hardware-support gates](docs/DUCK_POLYGLOT_IMPLEMENTATION_PLAN_V2.md); language ownership is not a claim of universal device support.

## Ecosystem consolidation

The repository constellation map explains which projects belong to the same product family, what should remain independent, and which integrations need versioned contracts:

- [Consolidation plan](docs/ECOSYSTEM_CONSOLIDATION_PLAN.md)
- [Machine-readable map](federation/ecosystem-map.v1.json)

Validate the map against the pinned source-federation registry:

~~~sh
python tools/validate_ecosystem_map.py
python -m unittest tests.test_ecosystem_map -v
~~~

## Status

Duck is under active development. Boot, kernel, desktop, and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A federated source checkout does not by itself make a workbench a kernel feature or a bootable capability.

**Explore:** [Architecture](ARCHITECTURE.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Ecosystem consolidation](docs/ECOSYSTEM_CONSOLIDATION_PLAN.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](federation/ecosystem-map.v1.json) · [DAK dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Duck platform-federation contracts

[reaper-ops/platform_federation.rpr](reaper-ops/platform_federation.rpr) · [Integration contract](reaper-ops/README.md)

Checks subsystem ownership and target maturity; no audio engine or privileged kernel operation is added.
