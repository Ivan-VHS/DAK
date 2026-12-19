# Ponble host-game integration v1

**Contract:** `dak.ponble-host-profile.v1`  
**Game package:** Ponble 0.6.1-alpha  
**Product:** Duck  
**Repository owner:** DAK  
**Status:** host catalogue + isolated CMake wrapper + Reaper policy; launcher wiring pending

## Ownership

| Layer | Owner | Responsibility |
|---|---|---|
| Combat policy | Reaper | Pure, deterministic rule checks and calculations |
| Native game | Ponble | C++20 combat resolver, X11 rendering, input, replay and existing audio |
| Host desktop and game catalogue | Duck / MORA / Illidia | Catalogue identity, install state, user consent and future process lifecycle |
| OS enforcement | Duck native services / kernel | Process identity, filesystem permissions, session ownership and capability enforcement |

The game is not linked into the kernel. The integration is an optional host-side build target and must not change the existing DAK C11 boot/runtime targets.

## Current package profile

- Version: `0.6.1-alpha`
- Platform: Linux x86_64 with X11
- Build: C11 + C++20, CMake, Python 3.8+ for source-data validation
- Optional tools: ffplay and Node.js
- License in upstream package: Apache-2.0

The source archive is approximately 155.8 MB and remains an external build artifact. The manifest records its SHA-256 and expected extraction path. A future release workflow can place the archive in GitHub Releases or another immutable artifact store; this integration change does not upload the large binary archive into Git.

## Build boundary

`projects/ponble/CMakeLists.txt` is a standalone wrapper around the upstream source. It is configured separately from the Duck root project, so C++20 and X11 are not silently enabled for the OS kernel build. The wrapper refuses non-Linux and non-x86_64 targets instead of implying untested portability.

## Launch-policy contract

`policy/specs/gaming/ponble_host_profile_v1.rpr` accepts only the recorded host profile and a launch request with:
- executable basename `ponble`;
- explicit user confirmation;
- no shell interpreter;
- no elevation;
- empty argv until a reviewed argument allowlist exists.

The policy does not inspect the filesystem, resolve an executable path, grant capabilities or create a process. Native Duck code must independently resolve the chosen installed package, verify its path and package provenance, enforce user/session scope and start the process through a direct host process API.

## MORA / Illidia

The MORA catalogue entry identifies Ponble as a game under the existing Illidia domain. The Qt reference shell currently enumerates catalogue rows only; selection-to-process launch is not implemented. Do not upgrade the entry's maturity until the native launcher adapter, install-state model, user confirmation UI and process lifecycle tests exist.

## Acceptance gates

1. Source archive checksum matches the manifest.
2. Upstream Ponble CTest passes from the isolated wrapper on Linux x86_64.
3. DAK Reaper policy test passes on the reference runtime and bytecode VM.
4. Native launcher resolves only an installed, verified Ponble binary and passes an argv vector directly, never a shell string.
5. User confirmation, cancellation, process exit, crash reporting and uninstall state have negative tests.
6. MORA/Illidia launches only through the approved host service; no kernel privilege is implied.
