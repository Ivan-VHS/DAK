# DAK System — Unified Application

**Status:** Versioned module catalogue and unified Mora entry point  
**Application ID:** `dak-system`

## Product shape

DAK exposes one top-level desktop application: **DAK System**. Mora remains the desktop/session shell. The tools and project workbenches appear as internal modules in the DAK System navigator; they are not separate desktop applications or separate icons.

The browser session reads `mora/system-modules.v1.json`. Internal modules render inside one DAK System window. Existing project processes remain separate unprivileged processes where a verified launcher exists.

## Repository mapping

| Project | Module responsibility | DAK integration status |
|---|---|---|
| DAK | Boot, kernel, device, storage, Mora and installer | Canonical OS source |
| Reaper | Language, compiler/toolchain and developer tools | Source at `projects/reaper`; user-space |
| Pytyliki | C11 diagnostics, bounded measurements and compute | Source at `projects/pytyliki`; user-space |
| OPlague | Read-only device and driver evidence | Source at `projects/oplague`; no driver installation |
| Builder-UPT | Build planning and packaging | External repository reference; no DAK source tree currently staged |
| DIND | Film and animation work orders | Federation manifest declares a source path, but current DAK tree does not contain it |
| Potreby | Native game | Source at `projects/potreby`; unprivileged user-space |
| Kungen | Handbook and learning library | External reference; excluded from source federation |
| Kaskad | Mathematical research and K3 | Integration reference; native Workbench not confirmed |
| SAM | Delivery governance | Integration reference; no production GitHub actuator in DAK |
| VentuSample | Audio/DSP and sample production | Source at `projects/ventusample`; sole audio/DSP owner |

No changes are made to Noi. Audio/DSP remains owned only by VentuSample and is not moved into the DAK kernel.

## Execution policy

- A module catalogue entry does not imply an installed executable.
- Modules do not build or execute automatically at startup.
- Native workbench launches are user-initiated and remain under the existing package-contained launcher policy.
- No shell interpreter, privilege escalation, driver installation or implicit kernel authority is added.
- Host tests, browser previews and architecture manifests are not evidence of Ring 3 execution or a successful installed desktop session.

## Verification gates

The native catalogue and BIOS/UEFI installed-session checks must prove the one-app entry point independently. Kernel DABI64 dispatch, Ring 3 execution, ELF loading, compositor/session startup and every native provider retain their own evidence gates.
