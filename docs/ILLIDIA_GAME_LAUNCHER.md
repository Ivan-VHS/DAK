# Illidia executable launcher — implementation contract v1

**Owner:** DAK  
**Runtime boundary:** host-side, unprivileged user-space process  
**Entrypoints:** `dak illidia` and `illidia`  
**Implementation:** `dak/illidia.py`

## Responsibilities

Illidia owns a local game library and explicit launch workflow. It does not install software, modify host security policy, launch discovered files automatically, or provide browser code with process authority.

The library stores a stable game ID, display name, canonical executable path, PE/ELF format, architecture, backend preference, optional bottle label, argument vector, SHA-256, digest approval and last launch result. Library records are versioned and atomically replaced.

## Inspection and launch rules

- PE files are checked for a bounded DOS/PE header, supported machine type and PE32/PE32+ optional-header magic.
- ELF files are checked for ELF class, byte order, executable/shared-object type and supported machine type.
- The target must resolve to a regular local file within the supported size bound.
- Native ELF launch requires a Linux host, matching CPU architecture and the existing execute bit. For supported mismatches, the shared DuckBridge planner may select Box64 or QEMU user-mode translation; the required target sysroot and libraries remain the caller's responsibility. Illidia does not run chmod or install a translator.
- Windows hosts start compatible PE files directly. Linux x86-64 hosts select Proton or Wine, or a user-named existing Bottles/CrossOver environment.
- Automatic Linux PE selection prefers Proton, then Wine. The per-game compatibility-data directory is isolated under the Illidia data root.
- Runtime discovery reads local executable paths and Steam installation locations only. It does not install or initialize runtimes.
- User arguments are passed as an argument vector. Process creation always uses `shell=False`.

Before the first process start, the user must explicitly approve the current executable SHA-256 using `--confirm-unverified`. A changed digest becomes unapproved until reviewed. This approval is local and does not claim malware scanning or Authenticode verification.

## Potreby application source and runtime

The DAK Illidia entry is `apps/potreby/illidia-entry.v1.json`; its JSON contract is `schemas/illidia-game-entry.v1.schema.json`. It pins the upstream `Ivan-VHS/Potreby` commit and identifies the product source, integration contract and license-status document. The DAK runtime integration lives under `projects/potreby`.

The native app target is `potreby_native`, enabled through `POTREBY_BUILD_NATIVE=ON`. Its build plan configures the DAK root CMake project, builds the target and runs the focused Potreby/Game Engine/native smoke tests. Illidia searches the expected CMake output locations and a bounded build directory tree for `potreby_native` or `potreby_native.exe`.

The upstream Potreby repository uses SHA-256 Git object identifiers, unlike the SHA-1 DAK superproject. It is therefore represented by an immutable source reference in `federation/potreby-source.v1.json`, not by an invalid mixed-format gitlink. The source repository remains authoritative for its own history.

## Commands

~~~sh
dak illidia runtimes
dak illidia add /path/to/game.exe --backend auto
dak illidia add /path/to/game --name "Native Game"
dak illidia list
dak illidia inspect GAME_ID
dak illidia launch GAME_ID --confirm-unverified
dak illidia remove GAME_ID
dak illidia catalog
dak illidia build-potreby
dak illidia register-potreby
~~~

## Known boundaries

The host launcher is not yet a privileged authenticated Mora-to-DAK process broker. No native NT/Win32 loader is implemented inside the DAK kernel. Game-store manifests, cloud saves, achievements, overlay management, automatic dependencies, DXVK/VKD3D installation, kernel sandbox policy and anti-cheat compatibility are not provided. A process-start result is not a compatibility verdict.

## Verification

Run the focused cross-platform tests:

~~~sh
python -m unittest discover -s tests -p "test_illidia.py" -v
python -m compileall -q dak
~~~

The CI workflow `.github/workflows/illidia.yml` runs the PE/ELF header, library, digest-approval and process-boundary tests on Linux and Windows hosts. Mock process tests verify argv handling and `shell=False`; they do not launch commercial games or certify Proton/Wine compatibility.
## Stage Omega / IGG1 alpha

The Reaper policy contract is `DAK/compat/illidia_translation_fabric.rpr`; the Potreby example pact is `apps/potreby/illidia-compatibility-pact.rpr`. The host-side encoder/verifier is `python/dak/illidia_fabric.py`, exposed through `dak illidia compile-graph` and `dak illidia inspect-graph`.

The first slice implements:
- a fixed-width IGG1 header, typed node and edge tables, bounded UTF-8 string table and embedded RPR sidecar;
- BLAKE3-256 integrity verification (provided by the optional `illidia-fabric` extra);
- bounded node/edge checks, reference validation, unique IDs/edges and DAG cycle detection;
- PE/ELF header-derived root nodes plus explicit unresolved sysroot/provider, mandatory sandbox and RPR gates;
- deterministic output with atomic file replacement and read-only inspection.

The slice does **not** implement full import/export analysis, full intent extraction, BLAKE3 signing, Ed25519 trust, RPR execution, session materialization, provider loading, namespace isolation, cgroup/eBPF enforcement, runtime probes, adaptive dispatch or Mora IPC. An IGG file is a verified description, not an authorization token or executable launch plan. It never changes the existing launch path.
