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
## Stage Omega — IGG1 compatibility graph (alpha)

Illidia can compile a bounded PE/ELF metadata graph into the binary IGG1 format and verify the graph before any launch decision. The graph uses a BLAKE3-256 digest over its body, typed nodes, a UTF-8 string table, dependency edges and an embedded RPR pact. Dependency edges are checked for dangling references, duplicates and cycles.

Install the optional digest provider:

~~~sh
python -m pip install -e ".[illidia-fabric]"
~~~

Compile a graph from an executable and an explicit RPR sidecar:

~~~sh
dak illidia compile-graph /path/to/game.exe \
  --output /path/to/game.igg \
  --pact apps/potreby/illidia-compatibility-pact.rpr

dak illidia inspect-graph /path/to/game.igg
~~~

The first implementation is intentionally bounded. It reads PE/ELF headers and file identity; it does not yet parse PE import/export tables, extract game assets, infer a complete L0 intent graph, resolve symbols/thunks, or verify target libraries. PE graphs identify DuckBridge as a plan-only provider and an external Windows sysroot; ELF graphs identify a host-provided ABI dependency. The mandatory sandbox and RPR pact gates are recorded in the graph.

**Verification is not execution or trust.** IGG1 graphs are currently unsigned. The RPR sidecar is embedded and UTF-8 checked, not executed by Reaper or enforced by a kernel verifier. Graph inspection does not run the executable, start a compatibility provider, probe runtime behavior, create namespaces/cgroups, inject eBPF, or authorize process launch. Its result explicitly reports `launch_eligible=false`.

The remaining Stage Omega components—Ed25519 signing, authenticated DAK Compatibility Broker, mandatory session sandbox, provider loader/negotiation, instrumented probe, runtime monitoring/eBPF thorns, adaptive thunk dispatch and Mora session IPC—remain **not integrated**. The existing explicit user-space launcher and SHA-256 review path remain unchanged.
