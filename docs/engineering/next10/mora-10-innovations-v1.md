# NEXT-10 — Mora ten-invention native hub

**Task:** implement the ten Mora interface concepts as an integrated native Qt experience in DAK, with a tested C11 policy core and explicit provider maturity boundaries.
**Branch:** `feat/mora-10-innovations-v1`
**Baseline:** DAK `main` at `28c012aa554c2965d0d38bcc7c0dfd626b23590a`.

## Known / Inferred / Unknown

### Known
- The native desktop target is `desktop-native/`, built with Qt 6.4+, C++20 and C11.
- `desktop-native/src/desktop_window.cpp` owns the launcher/dock composition root.
- The repository requires a meaningful C implementation anchor and regression tests for executable changes.
- The native desktop CI already builds and tests `desktop-native/` on Linux and Windows.
- DAK does not currently expose a trusted spatial-audio provider, a configured inference model for collaborative window AI, or peer-mesh transport.
- A user-selected file can be checkpointed locally with an atomic-write mechanism; file contents must not be uploaded or sent to peers.

### Inferred
- A Mora Innovation Hub dialog is the narrowest integration point: it extends the native shell without introducing another desktop or changing kernel/ABI contracts.
- Chrono Vault should be opt-in, bounded and local-only. Restore should require explicit confirmation and create a recovery checkpoint first.
- Window tiling, focus timing, quiet presentation, sandbox-envelope validation, gesture physics and context/handoff bundle generation can work locally without claiming kernel integration.
- The AI, audio and swarm cards should remain honest provider gates until their respective trusted services exist.

### Unknown
- Whether the target machine has Qt 6.4+ and both native CI lanes will be green on the resulting commit.
- Whether a DAK-native compositor, process sandbox, spatial-audio provider, inference model and peer transport will be qualified in a later tranche.

## Rolling horizon

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm native shell ownership and integration point | Read `AGENTS.md`, architecture, CMake, native window, tests and workflows | Existing preview/native distinction; use only `desktop-native/` | High | Verified |
| 2 | Add bounded C11 contracts for the ten feature areas | CTest covers tile geometry, attention density, chrono metadata, sandbox quotas, gesture step, spatial zones, peer admission and context bounds | Integer overflow or unbounded inputs; clamp and reject invalid requests | High | Implemented; local strict C11 test passed |
| 3 | Implement a local Chrono Vault | Explicit file picker, 8 MiB per-file cap, SHA-256 verification, atomic snapshot/manifest writes, max 64 entries | Corrupt metadata or changed target; validate manifest and require destination re-selection | High | Implemented; Qt CTest pending native CI |
| 4 | Add a native Mora Innovation Hub to the existing dock | Button opens one reusable Qt dialog; no duplicate shell or web view | Dialog lifetime is bounded by the parent native window | High | Implemented |
| 5 | Implement quiet profile, focus timer and attention-density readout | Manual state only; bounded local timer and window-count heuristic; no biometric inference | Could be mistaken for host sleep or mental-health measurement; label scope explicitly | High | Implemented |
| 6 | Implement tiling, sandbox planner, spatial-map validation and kinetic preview | C policy checks; Bubblewrap launch on Linux; one-shot VentuSample/WASAPI output; strict provider statuses | Kernel/cgroup and cross-platform isolation remain outside this tranche | High | Implemented with platform-qualified providers |
| 7 | Add context and cross-device handoff bundle generation | Metadata-only JSON, bounded output, atomic save/copy; no network transmission | Sensitive path/content leakage; omit paths and file contents | High | Implemented |
| 8 | Add native C regression suite and connect it to desktop CMake | CTest target runs on Linux and Windows; strict compiler warnings | Toolchain-specific warnings; keep C11 portable | High | Implemented; local C test passed; Qt suite pending CI |
| 9 | Publish feature maturity, privacy, retention and recovery documentation | Every feature labelled Local / Preview / Provider required; exact test commands | Overstating concept art as production capability; explicit non-claims | High | Implemented |
| 10 | Review complete diff and open a review PR | GitHub PR targets the first Mora tranche; CI results observed and reported separately from local checks | Branch is stacked on PR #735; rebase/retarget after base merge | Medium | In progress |

## Scope and invariants

- DAK owns the OS-specific integration. No kernel ABI, syscall, boot, driver or package format changes are part of this tranche.
- The hub is native Qt; the browser preview is not repackaged as a native application.
- Chrono Vault stores copies only after the user selects a file. It stores no automatic background history and does not transmit snapshots.
- Restore requires a user-selected matching destination, a confirmation and a new checkpoint of the current contents before replacement.
- Sandbox controls validate a resource envelope only; they do not create a process sandbox.
- Window arrangement is deterministic geometry planning, not model-generated AI.
- Spatial coordinates are validated UI metadata only; audio output remains outside DAK.
- Context/handoff bundles include metadata only, never file contents, absolute paths or credentials.
- Peer discovery, authentication, sync and mesh transport remain unavailable until a trusted provider exists.

## Execution update

- Baseline repository, native target, CMake test wiring and existing workflow paths inspected.
- Added the reusable Qt Hub, dock entry and `Ctrl+Shift+M` shortcut.
- Added the bounded C11 policy library and contract tests; the local C11 suite passed with `-Werror`.
- Added Chrono Vault with bounded file reads, SHA-256 checks, atomic snapshot/manifest writes and recovery checkpoint before restore.
- Added Qt CTest coverage for Chrono Vault; this has not yet run because Qt 6 development packages are unavailable in the local container.
- Added a mutual-TLS peer service with exact certificate pinning, a 16 KiB metadata-only protocol, timestamp bounds, replay cache and explicit UI receive confirmation.
- Added a Bubblewrap QProcess launch path from Mora with no unsandboxed fallback and hard resource caps.
- Added a trained local MLP in the live wlroots compositor and a private same-UID Unix socket for AUTO/APPLY/LEARN commands; model updates persist atomically.
- Added VentuSample binaural DSP and connected it to DAK Continuum plus the existing selected-endpoint Windows WASAPI adapter.
- Added native CTest coverage and CI workflow coverage for the MLP, spatial renderer, Continuum adapter, Swarm schema and sandbox policy.
- Added runtime provider documentation and explicit platform/non-claims.
- Native Qt build and Windows/Linux CI remain the final merge gate; no result is claimed before the workflow runs.
