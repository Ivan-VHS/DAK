# Illidia — DAK game library and executable launcher

Illidia is the local game catalogue and explicit process-launch entry point for DAK. It is a host-side user-space tool. It does not give Mora's browser panel arbitrary process-spawn authority and it is not a kernel-level Windows compatibility layer.

## Supported executable types

| File | Host | Launch path |
|---|---|---|
| Linux ELF32/ELF64 | Linux, matching CPU architecture | Direct native process; otherwise supported Box64/QEMU user-mode translation when its target libraries and ABI are present |
| Windows PE32/PE32+ | Windows, matching CPU architecture (x86 on x86-64 is allowed) | Native Windows process |
| Windows PE32/PE32+ | Linux x86-64 | Installed Proton or Wine; optionally a named existing Bottles or CrossOver bottle |
| Other host/architecture combinations | Any | Rejected with a diagnostic; no unqualified translation is attempted |

Illidia reads the PE/ELF headers before registration. It does not infer that a file is safe or compatible merely because its header parses. ELF files must have execute permission. Illidia never changes file permissions for the user. The shared DuckBridge planner may select Box64 or QEMU user mode for a supported non-native ELF architecture; this is CPU/ABI translation only and does not supply a target sysroot or libraries.

On Linux, runtime discovery is local and read-only. Automatic PE selection prefers Proton, then Wine. Bottles and CrossOver require an explicit existing bottle name. Illidia does not download, install, update or initialize a system runtime. Proton and Wine receive a per-game compatibility-data directory under the Illidia data root. Bottles and CrossOver manage their own named environments.

## Install and use

Install the DAK tooling from a checkout:

~~~sh
python -m pip install -e .
~~~

The commands are available as either `dak illidia` or the standalone `illidia` entry point.

Register a Windows executable on Linux:

~~~sh
dak illidia add "$HOME/Games/My Game/game.exe" --name "My Game" --backend auto
dak illidia inspect my-game
dak illidia launch my-game --confirm-unverified
~~~

Register and start a native Linux executable:

~~~sh
dak illidia add "$HOME/Games/My Game/MyGame" --name "My Game"
dak illidia inspect my-game
dak illidia launch my-game --confirm-unverified
~~~

For Bottles or CrossOver, select the exact installed bottle:

~~~sh
dak illidia add "$HOME/Games/My Game/game.exe" --name "My Game" --backend bottles --bottle "Gaming"
~~~

The first launch requires an explicit approval of the executable's SHA-256 digest. If the executable bytes change after approval, Illidia requires review again. This is a local user decision, not a malware verdict or a digital-signature guarantee.

All process creation uses a literal argument vector with `shell=False`. The launch working directory is the executable's parent directory. An optional `--wait` records the exit code. A successful process start does not guarantee graphics, audio, input, networking, DRM or anti-cheat compatibility.

## Potreby integration

Potreby is registered as a first-party entry in `apps/potreby/illidia-entry.v1.json`. The entry links:

- upstream product canon, source bundle and integration contract in `Ivan-VHS/Potreby`, pinned to an immutable commit;
- DAK-owned combat and HopeYouRise engine targets in `projects/potreby`;
- the optional native Qt host target `potreby_native`;
- explicit build, test and executable-discovery commands.

The upstream Potreby repository uses SHA-256 Git object IDs, while DAK's repository uses SHA-1 IDs. For that reason the upstream checkout is recorded as a pinned immutable source reference rather than a Git submodule. The DAK-owned integration remains in `projects/potreby`; no second mutable source copy is created.

Show the entry's readiness:

~~~sh
dak illidia catalog
~~~

Build and test the native application, when CMake, a C/C++ toolchain and Qt 6.4 Widgets/Multimedia are installed:

~~~sh
dak illidia build-potreby
~~~

Register the resulting executable in the local game library:

~~~sh
dak illidia register-potreby
dak illidia inspect potreby
dak illidia launch potreby --confirm-unverified
~~~

Building and registration are explicit commands. Neither happens during catalog discovery, repository checkout or Illidia startup. If the native host has not been built, the catalog reports `needs-build` instead of inventing a runnable executable.

## Library and data boundaries

The local JSON library is stored at:

- Linux/macOS: `$XDG_DATA_HOME/DAK/Illidia/library.v1.json`, or `~/.local/share/DAK/Illidia/library.v1.json`;
- Windows: `%USERPROFILE%/.local/share/DAK/Illidia/library.v1.json` unless an absolute `XDG_DATA_HOME` is configured.

The library stores paths, argument vectors, file hashes, approval state and the last launch result. Removing a record never deletes the executable or its compatibility prefix. Writes use a temporary file, fsync and atomic replace.

The current launcher is a host-side user-space process starter, not a privileged DAK process broker. Native Mora window integration, authenticated DAK IPC, kernel-enforced game sandboxing, store-account integration, cloud saves and game compatibility ratings remain separate work and are not claimed here.

---

## Illidia v2 — GameWeave execution intelligence

Illidia v2 keeps the v1 library, executable formats, explicit registration, DuckBridge ownership and process boundary. The new planning layer composes existing providers; it does not replace Wine, Proton, Box64, QEMU, DXVK or VKD3D-Proton.

### GameWeave and CompatDNA

GameWeave builds a deterministic dry-run graph with separate identity, CPU, operating-system ABI, graphics, runtime and process-session nodes. It returns the DuckBridge argv/environment plan and a SHA-256 plan digest. A plan is not a process start and does not create a compatibility prefix.

CompatDNA reports independent evidence for CPU translation, OS ABI, graphics loader, runtime discovery, anti-cheat and gameplay. Unknown evidence stays `UNKNOWN`; there is no synthetic compatibility percentage. A runtime found on disk is not proof that a game starts, renders, saves, connects or passes anti-cheat.

Commands:

~~~sh
dak illidia runtimes --capabilities
dak illidia plan GAME_ID
dak illidia explain GAME_ID
dak illidia compat GAME_ID
dak illidia diagnose GAME_ID
dak illidia report GAME_ID --redact
~~~

The plan command is read-only: it inspects the selected binary, queries local host capabilities, detects runtime entry points and builds a DuckBridge plan. It does not call a package manager, run a runtime, access the network, create a prefix or start a game.

### Approval binds the executable and execution plan

The v1 `approved_sha256` field is retained. New records also have an optional `approved_plan_sha256`. A launch without a matching pair of approvals requires `--confirm-unverified`. The plan digest includes the executable digest, selected backend, argv/environment plan, host OS/architecture and a local runtime fingerprint. It also binds the local CPU-feature, memory and GPU/Vulkan capability inventory. `dak illidia inspect` now displays executable integrity approval and current execution-plan approval as separate states. The fingerprint hashes detected runtime entry-point contents when the file is a regular file no larger than 512 MiB; larger or non-regular entry points are not content-hashed.

This is a local change-detection and user-approval gate. It is not malware scanning, publisher verification, Authenticode verification or a guarantee against every filesystem race.

### Runtime Capsule

Capsule stores Illidia-owned runtime graph metadata per game. It can initialize and inspect a runtime lock, snapshot that metadata and restore it:

~~~sh
dak illidia capsule init GAME_ID
dak illidia capsule inspect GAME_ID
dak illidia capsule snapshot GAME_ID
dak illidia capsule rollback GAME_ID --snapshot SNAPSHOT_ID
~~~

**Current implementation boundary:** Capsule snapshots cover Illidia's runtime-lock metadata only. They do not copy, freeze, or restore the external Wine/Proton prefix, user saves, game files, shader caches owned by a driver, or runtime installation files. The command output states this explicitly. A complete filesystem Copy-on-Write capsule needs a separately qualified filesystem/container provider and is not claimed here.

### ShaderVault

~~~sh
dak illidia cache status GAME_ID
dak illidia cache clean GAME_ID
~~~

ShaderVault currently inventories and clears only the Illidia-owned `shader-cache/GAME_ID` directory. DXVK, VKD3D-Proton and GPU-driver caches are not attached or modified by this implementation. The provider adapter points to those systems without reimplementing them.

### FramePulse

FramePulse analyzes externally captured frame-time samples; it does not inject into or instrument a running game. The input is JSON containing a `frame_times_ms` array:

~~~json
{
  "frame_times_ms": [16.4, 16.7, 16.5, 24.2, 16.6]
}
~~~

~~~sh
dak illidia benchmark GAME_ID --frame-times ./frame-times.json
~~~

The report includes mean/p50/p95/p99 frame time, frame-time-derived average FPS, 1%/0.1% low estimates and a statistical outlier fingerprint. Root-cause inference remains `unknown` until live GPU/CPU/driver telemetry is connected and independently validated.

### Potreby and first-party native games

The existing Potreby v1 source pin, build allowlist, explicit build command and explicit registration flow remain unchanged. GameWeave may plan a registered native ELF application through the same launch interface. Building Potreby remains a build-system responsibility; Illidia only exposes the existing explicit integration commands.

### Kernel-facing gaming substrate

The proposed DAK GameSync, GameQoS and GameIPC APIs are recorded in `contracts/illidia/dak-game-substrate.v1.json` and `docs/ILLIDIA_KERNEL_SUBSTRATE_V1.md`. Their maturity is `specified-not-integrated`. GPU submission is `not-implemented`. No kernel service, NT loader, DirectX implementation, driver or privileged process broker is added by the host-side Illidia change.

The intended boundary is:

- **Kernel:** bounded process/thread primitives, synchronization, capability-checked IPC, resource accounting and scheduler-enforced QoS limits.
- **User space:** Illidia, DuckBridge, Wine/Proton, CPU translators, Vulkan, DXVK and VKD3D-Proton.
- **Mora:** a presentation/client layer; it does not receive process-spawn authority from a browser surface.

### Versioned contracts

- `schemas/illidia-game-entry.v2.schema.json`: future game-entry preferences without replacing the existing Potreby v1 source manifest.
- `schemas/illidia-gameweave-plan.v1.schema.json`: explainable dry-run graph and launch plan.
- `schemas/illidia-compat-dna.v1.schema.json` and `schemas/illidia-compatibility-ledger.v1.schema.json`: evidence and maturity.
- `schemas/illidia-runtime-lock.v1.schema.json`: per-game metadata lock.
- Existing v1 library and launch schemas accept the additive plan-approval fields; existing v1 records remain readable.

## v2 verification

~~~sh
python -m unittest discover -s tests -p "test_illidia*.py" -v
python -m compileall -q python/dak tools/compat/dak
~~~

The new tests exercise local inventory parsing, deterministic plan construction, no-fake-rating semantics, runtime fingerprint changes, frame-time validation, metadata snapshot integrity and per-game cache boundaries. They do not certify commercial game compatibility or physical GPU performance.
