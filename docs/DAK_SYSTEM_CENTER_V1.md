# DAK System Center v1

## Product boundary

DAK System Center is one native Mora application registered as system-tools.
The ten domains below are sections of this one application. They are not ten
separate packages, processes, launchers, or install records.

The application is compiled into the existing dak-desktop host executable.
It is not a DAK ring-3 executable: the production user-process ABI and native
application runtime remain separate kernel milestones.

## Unified modules

| Original direction | Integrated surface | Verified boundary |
|---|---|---|
| Reaper Flow Studio | Reaper workbench entry in the Flow tab | Starts only from the trusted workbench catalogue and only when the package is present. |
| Pytyliki Hardware Sentinel | DAK native hardware monitor panel | Host sensors are platform-dependent; unsupported readings remain unavailable. |
| Noi Sovereign Viewer | Native audio endpoint panel; optional VentuSample workbench | The Noi player is not in the current DAK package root. No video/HDR/zero-copy support is claimed. |
| OPlague Device Mapper | DAK native device and driver panel | Inventory is bounded; changes require explicit confirmation and remain host/platform-dependent. |
| SAM Merge Engine | Merge status and integration boundary | No autonomous merge is exposed until a SAM runtime, policy and authorization contract are federated. |
| Kaskad Resource Orchestrator | Read-only resource snapshot | Does not modify scheduler, affinity, frequency or voltage. |
| Builder-UPT Deployer | Existing DAK transactional package store (native/pkg/duckpkg.py) | Local .tar* packages, manifest verification and SHA-256; no encrypted update container or BLAKE3 claim. |
| DIND Isolation Core | Existing DAK Bubblewrap runner (native/security/dak-sandbox.py) | Linux only; read-only workspace, resource limits, no network, and no unsandboxed fallback. |
| Potreby System Analytics | Read-only host facts | Reports facts supplied by the host APIs; does not invent kernel telemetry. |
| Kungen Shell & Launcher | Mora-native system surface | Mora remains the single desktop shell; Kungen visual direction does not create a competing launcher. |

## Security invariants

- The desktop catalogue is the only workbench launch authority.
- External workbenches start as separate user-mode processes, after user confirmation,
  without a shell interpreter or privilege elevation.
- Package installation is limited to the current user's application-data directory.
- Package archives are validated by the existing DAK package manager. The UI does
  not execute package hooks.
- Driver operations are delegated to the existing native adapter and require its
  own operator-confirmation path.
- Sandbox execution is offered only when the Linux Bubblewrap backend is present.
- Missing or unverified providers are reported as unavailable, never simulated as ready.

## Build and archive

native-desktop.yml configures the Windows x64 Qt 6 host build, runs
the native desktop contract tests, deploys the Qt runtime and adds the unified System Center to the existing portable DAK desktop archive:
DAK-Native-Desktop-Windows-x64.zip.

The archive contains the Mora runtime catalogue and the host executable with its
Qt runtime. Its BUILD-CLASS.txt explicitly identifies it as a Windows host build,
not a native DAK kernel/user-process executable.

## Current release status

The source integration is implemented in this branch. A production archive is
considered verified only after the workflow's CMake build, CTest suite and package
staging job complete successfully. A repository commit or successful manifest
validation alone is not release evidence.
