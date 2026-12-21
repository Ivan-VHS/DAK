# Mora v4.0 — ten innovation concepts in DAK

This implementation brings the ten concepts from the Mora reference board into the existing **native Qt desktop** as the **Mora Innovation Hub**. Open it from the native dock using **Mora Lab**, or press **Ctrl+Shift+M**.

The implementation follows DAK's native desktop boundary in `desktop-native/`. It does not replace the browser preview, create a second shell, or change kernel, syscall, boot, driver, package or user-process ABI contracts.

## Feature status

| # | Reference concept | Implemented behavior | Maturity and boundary |
|---:|---|---|---|
| 01 | Sleep / morphic UI | Awake, Quiet and Deep Focus profiles persist locally and adjust the Hub window's opacity. | Local UI presentation only. Does not suspend DAK, dim the whole desktop or change power policy. |
| 02 | Chrono file explorer | Chrono Vault creates explicit file snapshots, verifies SHA-256, and writes snapshots/manifests atomically. Restore requires the user to select the same original file, confirm replacement, and create a recovery snapshot first. | Local file vault. Maximum 8 MiB per file and 64 manifest entries. No background watcher, full-disk history, cloud sync or encryption. The local manifest stores the source path so restore can be bound to the exact file. |
| 03 | Dynamic AI window collaborator | C11 policy core calculates a bounded tile plan for up to eight windows from the current screen geometry. | Deterministic geometry preview only. No AI model is configured and no host windows are moved. |
| 04 | Cognitive attention hub | A monotonic 25-minute focus timer and visible-window density heuristic are available locally. | UI-load heuristic, not a measurement of human attention, health or mental state. No biometrics. |
| 05 | Acoustic 3D space | VentuSample C11 binaural renderer produces offline stereo PCM; DAK Continuum publishes a generation-bound buffer and the Windows host routes it to a user-selected WASAPI endpoint after confirmation. | HRTF-style approximation, not individualized measured HRTF. Current hardware playback adapter is Windows-only; no background/real-time capture. |
| 06 | Modular sandbox containers | Mora launches selected programs through DAK's Bubblewrap runner with unshared namespaces, cleared environment, read-only workspace by default and bounded rlimits. | Linux host provider only. This is Bubblewrap/user-namespace isolation, not a new kernel capability domain or cgroup CPU bandwidth guarantee. |
| 07 | Kinetic gesture memory | Hub scrolling uses Qt's kinetic scroller; C11 computes a bounded fixed-point inertia step. | Active inside this Hub only. This is not yet a compositor-wide gesture service. |
| 08 | Cross-app context assistant | A bounded metadata-only context envelope is validated and copied to the local clipboard. | No file content, absolute paths or credentials are included. No external AI inference is sent. |
| 09 | Interface chameleon | Studio, Focus and Presentation profiles persist and adjust Hub typography. | Local presentation profiles. DAK's black/white/yellow semantic palette is retained; no camera or ambient sensing. |
| 10 | Swarm / network symbiosis | Manual one-shot TCP handoff with TLS 1.2+, mutual certificate validation, exact SHA-256 peer pinning and strict metadata-only JSON schema. | No discovery, auto-pairing, file transfer, remote commands or continuous sync. Certificates are exchanged out-of-band. |

## Chrono Vault storage and recovery

Chrono Vault uses the user's application-data directory under `chrono-vault/`. It stores a local JSON manifest and one content snapshot per entry. Each entry contains the source path, display name, size, timestamp, stored filename and SHA-256 digest.

Safety properties:

- A user must select each source file explicitly. There is no directory crawler or background file watcher.
- Files larger than 8 MiB are rejected before their contents are copied.
- Symbolic links and non-regular files are rejected.
- Manifest metadata is bounded and validated before use. Snapshot filenames are UUID-derived and path separators are rejected.
- Snapshot and manifest writes use `QSaveFile` atomic commit.
- Restore requires a manually reselected canonical path matching the source path stored in the manifest.
- The snapshot's size and SHA-256 are verified before restore.
- The user must confirm. The current destination is checkpointed before replacement.
- The vault is local and unencrypted. Its confidentiality relies on the host user's filesystem permissions. Do not put sensitive material in it on a shared or untrusted account.
- There is a maximum of 64 entries. Remove entries through the Hub to reclaim space. The 8 MiB limit is per snapshot, not a total disk quota.

The manifest is local metadata; it is not uploaded by DAK. If the manifest or stored snapshot is malformed, Chrono Vault refuses the operation rather than guessing or overwriting the source.

## Build and test

From the repository root:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
```

Relevant test targets:

- `mora-innovation-core` — C11 contracts for geometry, heuristic bounds, Chrono metadata, quotas, fixed-point motion, spatial zones, peer admission, context size and explicit profile changes.
- `mora-chrono-vault` — local snapshot / restore, wrong-target rejection, recovery checkpoint, deletion and oversize-file rejection.

The existing `.github/workflows/native-desktop.yml` is the authoritative Linux and Windows Qt build path. The feature branch's CI results must be reviewed before merging.

## Deliberately deferred integrations

The concept board's system integrations now have real local providers: learned window layout inside the wlroots compositor, offline binaural DSP routed to a selected WASAPI endpoint, Bubblewrap process isolation on Linux and manually initiated mTLS metadata handoff. The remaining deferred work is a generative/semantic AI assistant, measured individualized HRTF and low-latency spatial output, cgroup-level resource scheduling and Windows sandbox provider, plus peer discovery and continuous authenticated sync.

The next tranche is separate: semantic/generative AI and multi-output window policy, individualized HRTF and real-time DSP, cgroup CPU/IO scheduling and Windows isolation, and optional authenticated peer discovery/continuous sync. Each needs its own threat model and tests before being promoted beyond the current bounded local provider.
