# Kaskad K3 host tool in the DAK release

**Delivery:** `release/bin/pytyliki-k3`  
**Source:** the independently versioned Pytyliki submodule, pinned in `federation/repositories.v1.json` and `federation/release-edition.v1.json`.  
**Mathematical provenance:** Ivan-VHS/Kaskad, revision `4bdd61024e8f719222d1cda4651294b9e16c23ec`.  
**Runtime boundary:** host user-space CLI; not a DAK kernel executable or a Stage 1 user process.

## What the release contains

The DAK release builder builds Pytyliki as C11, runs its complete CTest suite, requires the `pytyliki-k3` executable to exist, then installs it into:

```text
duckos/release/bin/pytyliki-k3
```

The peer source remains in `projects/pytyliki`; no Kaskad or Pytyliki source files are flattened into the DAK kernel tree. The release source archive includes the upstream Pytyliki K3 module's Apache-2.0 notice and retained license text.

## Commands

From the extracted DAK release directory on a compatible host:

```sh
./release/bin/pytyliki-k3 --help
./release/bin/pytyliki-k3 parse 50k0k
./release/bin/pytyliki-k3 add 999k999 1
./release/bin/pytyliki-k3 mul 50k0k 25
```

Successful operations emit one line of `pytyliki.k3.result.v1` JSON. The decimal result is a string so JSON consumers do not lose integer precision. The arithmetic domain is exact signed `int64`; inputs outside that domain are rejected. This does not provide arbitrary precision, K3-PAD, K3-RAW, rationals or general theorem evaluation.

## Verification gates

The release build fails when the K3 executable is not produced. Its own native CTest suite validates canonical notation, strict grammar, arithmetic, overflow and round trips. The release assembly runs smoke operations against the copied artifact, not merely against the build-tree executable.

## What this does not claim

DAK Stage 1 currently boots, validates its boot contract, initializes limited memory and halts. It does not create user processes, load an executable, provide a process scheduler or dispatch syscalls. Therefore this artifact is a real, separately runnable host program delivered by the DAK release—not a process running inside the DAK kernel. The native Qt Mora shell exposes it as the **Kaskad K3** calculator workbench: the panel resolves the executable only below the trusted DAK root, offers six fixed operations, passes operands as a `QProcess` argument array (never through a shell), validates the versioned JSON contract and signed-int64 domain, and enforces a short timeout. Each calculation is explicitly initiated by the user; no command is auto-executed. The browser shell remains informational and panel-only.

Kaskad remains the source of mathematical definitions and proof status. A passing implementation test is computational conformance evidence for this bounded C11 program, not a proof of a Kaskad theorem.
