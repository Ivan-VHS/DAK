# Duck repository and integration map

**Canonical host:** `Ivan-VHS/DAK`  
**OS product:** Duck  
**Source set:** eight peer repositories, pinned to exact `main` commits as of 2026-12-26.

## Complete peer source set

| Project | Duck source path | Original `main` commit | Git format | Ownership |
|---|---|---|---|---|
| Reaper | `ecosystem/Reaper` | `94e2f1882380c4946e8a329f5e3cd2b6a87b605c` | SHA-1 submodule | Language, parser/compiler/runtime, diagnostics, Studio/LSP/DAP, toolchain and ImageForge |
| Pytyliki | `ecosystem/Pytyliki` | `68b3787b0a2afc3823b38df853d7d137f20a0f6d` | SHA-1 submodule | C11 workstation, processor/host evidence, bounded benchmarks/compute and Embedded C tools |
| OPlague | `ecosystem/OPlague` | `b7b541043422561f28795ad549c52fce116c73c8` | SHA-1 submodule | Device/driver-package inventory, PE/signature evidence and GPU telemetry |
| VentuSample | `ecosystem/VentuSample` | `3a2fcb2fe1b66cc6ecc180e7f9cda025f156b7de` | SHA-1 submodule | Sample generation, offline audio, synthesis, DSP and workstation |
| Kaskad | `ecosystem/Kaskad` | `23a28b9b9a739188b4399d3dcbd16d16964d710b` | SHA-1 submodule | K3 mathematics, research corpus, claims/proofs/counterexamples and exact reference operations |
| SAM | `ecosystem-snapshots/SAM` | `a0f8013cb7be2df318b187fa3c6e0646154faee26ba8e620bcfa2349a3dac7e1` | SHA-256 tracked-tree snapshot | Merge policy, queue planning, decision receipts, fleet audits and GitHub auto-merge requests |
| Potreby | `ecosystem-snapshots/Potreby` | `bcc1328c1531d95e1eaa33511a14877b89846d427dee64c87d5d24a61f9070b8` | SHA-256 tracked-tree snapshot | C++20 fighting game, combat simulation, fighter data, assets, animation and packaging |
| DIND | `ecosystem-snapshots/DIND` | `f8544c4324d934f8a30f5adbc9855cb180f664849d9f926516033f24e9c3193f` | SHA-256 tracked-tree snapshot | Reaper-native AI production plans for animation, anime, films/video, continuity, VFX and delivery |

Kungen is intentionally excluded: it is not a Duck source checkout, dependency or Mora workbench entry.

## Why two checkout forms are necessary

The Duck superproject uses SHA-1 Git object IDs. SAM, Potreby and DIND currently use 64-character SHA-256 commit IDs, which GitHub rejects as gitlink pointers in Duck's SHA-1 tree. They are therefore imported as full tracked-tree snapshots rather than invalid submodule hashes. Their original SHA-256 commit IDs are preserved in the pin registry and import receipts.

The importer uses `git archive` at each exact source commit. It includes the complete tracked tree—dotfiles, CI workflows, tests, schemas, build scripts and committed binary assets—without importing the peer's `.git` directory. The original source commit and object format are stored in each receipt. These three snapshots do not contain their full Git histories; GitHub remains the authoritative history.

## Checkout and synchronization

For a fresh clone:

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
git submodule status --recursive
```

For an existing clone:

```sh
git submodule sync --recursive
git submodule update --init --recursive
git submodule status --recursive
```

The SHA-256 snapshots are ordinary tracked Duck files and are materialized by the dedicated import workflow. To refresh them, update `.architecture/sha256-peer-source-pins.v1.json` in a reviewed branch. Do not use `git submodule update --remote` in reproducible builds.

## Ownership and integration boundaries

- `ecosystem/<Project>` contains the five SHA-1-compatible canonical source checkouts.
- `ecosystem-snapshots/<Project>` contains complete tracked-tree snapshots for the three SHA-256-format peers.
- `federation/` contains contracts, registries, schemas and integration evidence, not duplicate source checkouts.
- `projects/` contains DAK-owned adapters, compatibility snapshots, build glue and integration tests. It is not an upstream mirror and must not be overwritten during synchronization.
- Reaper owns language/compiler semantics. Duck owns boot, kernel, DABI64, capability enforcement and Mora.
- Pytyliki and OPlague provide bounded/read-only evidence; neither installs or certifies physical drivers merely by being present.
- VentuSample is the sole audio/DSP owner.
- Kaskad owns mathematical claims and proof state.
- SAM may request GitHub auto-merge only; it must not bypass approvals, status checks, rulesets or protected branches.
- Potreby and DIND remain unprivileged user-space products, never kernel code.

## Functional maturity and external dependencies

A full source tree is present at each pinned revision, but a checkout is not the same as a running service. Each peer retains its own build and test matrix. Duck does not automatically build or execute imported tools.

- Reaper ImageForge needs optional Python packages and actual model weights.
- Pytyliki Software GPU is a bounded CPU implementation, not a physical GPU driver.
- OPlague host operations depend on supported Windows APIs and explicit elevation/confirmation.
- VentuSample's optional Qt workstation, VST3 SDK and .NET engine have separate requirements; offline DSP does not imply a live Duck audio driver.
- Kaskad distinguishes exact finite computations from mathematical proof.
- SAM's GitHub actuator needs authenticated least-privilege access and host-side reconciliation.
- Potreby's native renderer, animation coverage and release assets retain their documented maturity; a manifest is not proof of complete animation.
- DIND needs a configured host adapter, providers, model weights and media tools for actual rendering. A `PLAN_READY` result is a work order, not a completed film.

## Verification

From the repository root:

```sh
python tools/validate_duck_ecosystem.py
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel
ctest --preset dak-stage1-tests
```

The validator cross-checks source pins, federation and Mora registries, `.gitmodules`, actual SHA-1 gitlink IDs and SHA-256 import receipts. The DAK CMake/CTest matrix checks DAK host contracts for the selected profile; it does not certify every peer build or a booted OS.
