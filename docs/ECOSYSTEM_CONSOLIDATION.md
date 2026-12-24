# Ivan-VHS Ecosystem — Unified Operating Model

**Status:** consolidation baseline  
**Scope:** the nine repositories currently visible in the connected GitHub account.  
**Purpose:** define one owner for every product domain and one integration path for shared infrastructure. This index does not replace a product's own architecture, API, or safety documentation.

## 1. Product ownership

| Repository | Canonical responsibility | Must remain outside its scope |
|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | Operating system: boot, kernel, native platform contracts, system services, desktop, application catalog, package installation | Game logic, compiler semantics, generic benchmarks, driver analysis, audio DSP |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Fighting game: fighters, arenas, combat rules, game state, profiles and game assets | OS services, global audio engine, compiler/toolchain |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language: syntax, semantics, compiler, IR, diagnostics, standard library and language tools | Kernel policy, other products' domain logic, merge orchestration |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Host hardware characterization, bounded CPU/memory workloads and reproducible performance evidence | Driver lifecycle, kernel policy, audio/DSP |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device inventory, driver-package inspection, compatibility evidence and explicitly authorized device workflows | General benchmarking, OS/kernel ownership, audio/DSP |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Sole audio owner: sample generation, audio engine, DSP, musical time, routing, workstation and rendering | General OS services, generic hardware benchmarking |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | K3 positional system, mathematical definitions, claims, proofs, counterexamples and reproducible research | General compiler, OS, or repository-governance services |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Authored curriculum, technique references, learning sequence, safety notes and digital handbook | OS services, language semantics, unrelated task/merge systems |
| [SAM](https://github.com/Ivan-VHS/SAM) | CI/repository governance, PR eligibility, dependency-aware queue planning and requests to GitHub auto-merge | Product source code, product build ownership, bypassing checks or required review |

A repository owns its source and release evidence. Other repositories consume a versioned contract or a packaged release; they do not become alternate owners by copying the implementation.

## 2. Integration rules

1. **One domain, one owner.** Audio processing lives only in VentuSample. Compiler semantics live only in Reaper. Hardware measurements live in Pytyliki; device/driver evidence and authorized lifecycle operations live in OPlague. Game mechanics live in Potreby.
2. **DAK is the platform, not a monolith.** It owns installation, launch, permissions, OS APIs and system integration. A DAK-side adapter or application manifest may connect a product, but must not fork that product's business logic.
3. **Potreby is a first-class DAK application.** DAK owns the application lifecycle and package/launch contract; Potreby owns gameplay, fighters, arenas and player data.
4. **Contracts are explicit.** Cross-repository exchange uses a versioned schema, API or ABI with a named producer, consumer, compatibility rule and test. No implicit filesystem coupling or ambient native-library discovery.
5. **SAM is the control plane, not the merge engine.** Each repository remains responsible for its own build and tests. SAM may request GitHub auto-merge only after fresh evidence satisfies repository rules; it must never bypass required checks or reviews.
6. **Imports are inert by default.** A pinned peer checkout, manifest or package is not authorization to build, execute, load as a kernel module or grant privileges. Execution and privileged operations require an explicit owning-platform contract.

## 3. Canonical repository layout inside DAK

The intended separation is:

- `ecosystem/<Peer>` — one pinned upstream source checkout for an integrated peer.
- `projects/<product>` — DAK-owned integration adapters, manifests, tests or package overlays; not a second source of truth for the peer's product code.
- `federation/` — repository pins, integration graphs, schemas and peer contracts; metadata only, not another copy of peer source trees.
- `applications/`, `desktop/` and the package catalog — DAK-owned application discovery, installation and launch surfaces.

Do not move or delete existing directories just to match this layout. First identify every consumer, distinguish upstream source from DAK-owned adapter code, and migrate in a branch with tests.

## 4. Unified delivery and installation

- Each product repository owns its build, tests, version and release artifacts.
- CI build outputs are engineering artifacts. They are not called installers unless they are packaged, installable, documented and verified.
- User-facing surfaces use **Install / Installer / Installed / Update / Remove**. The word **build** is reserved for developer workflows.
- A distributable release identifies product/version, OS and architecture, package format, dependencies, checksums, signature/provenance, installation instructions and uninstall/update behavior.
- DAK owns the platform package/install path for applications integrated into DAK. A product may publish standalone packages too, but must not create a competing DAK-wide package manager.
- Missing installable artifacts must be labelled honestly as source-only, preview or not yet installable. A successful CI run is not proof of an installable release.

## 5. Consolidation findings to resolve

The current DAK tree shows several sources of structural drift:

- The same four peers are listed as Git submodules under both `ecosystem/` and `federation/`, with different recorded commits. The intended canonical checkout root is `ecosystem/`; the duplicate links must be removed only after all path consumers are verified.
- `federation/repositories.v1.json` describes `projects/*` as submodule paths, while `federation/repositories.v2.json` describes `ecosystem/*`. The current federation validator still loads v1, while the repository-federation workflow references the v2 schema. These need one validated source-of-truth contract.
- `ecosystem/registry.v1.json` contains an old DuckOS identity and a repository URL for `Ivan-VHS/DuckOS`; the current OS repository is `Ivan-VHS/DAK`. Preserve legacy identifiers only as explicit aliases, never as current product identity.
- The DAK root contains multiple overlapping integration registries and more than one hundred workflow files. Keep genuinely distinct domain checks; consolidate duplicated inventory, release, structure and governance jobs into shared reusable workflows after mapping their coverage.

These are audit findings, not claims that the migration is already complete.

## 6. Safe execution order

1. Reconcile the submodule manifest, `.gitmodules`, recorded gitlinks and validator around one canonical checkout root.
2. Mark stale registries as superseded and generate any compatibility projections from the canonical manifest.
3. Map repeated workflows by trigger, permissions, job, required check and artifact; combine only equivalent jobs and preserve required status-check names.
4. Standardize product release metadata and installation language, then connect DAK's installer to verified packages.
5. Add automated cross-repository contract checks and release readiness reports through SAM.

**Integrity rule:** no mass deletion, path rename, product merge, ABI change or release claim without a verified reference inventory, compatibility tests and a reviewable migration. The goal is fewer authorities and fewer duplicate mechanisms—not fewer safeguards.
