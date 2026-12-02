# DAK repository federation v2

**Contract:** `dak.repository-federation.v2`  
**Registry:** `federation/repositories.v2.json`  
**Schema:** `schemas/repository-federation.v2.schema.json`

DAK coordinates a connected engineering ecosystem without flattening independently owned repositories into a source-code monolith. The federation has three distinct storage roles and one separately governed mathematical peer.

## Canonical topology

| Location | Meaning | Authority |
|---|---|---|
| `ecosystem/` | Four exact upstream Git submodules | Upstream source, history, tags, license and current project state |
| `projects/` | DAK-owned integration and compatibility snapshots | DAK-specific adapters, compatibility patches and current local release inputs |
| `federation/` | Contracts, schemas, registries, integration graph and release policy | Cross-repository identity, interfaces, pins and release evidence |
| Kaskad | Independent mathematical research repository | Mathematical theory, definitions, proofs, counterexamples and reproducible computational evidence |

Only the following four entries are upstream Git submodules:

| Canonical checkout | Repository | Domain | License |
|---|---|---|---|
| `ecosystem/Reaper` | [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper) | Language, compiler tooling, Studio and policy runtime | Apache-2.0 |
| `ecosystem/Pytyliki` | [Ivan-VHS/Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Native C11 systems workstation and bounded processor inspection | MIT |
| `ecosystem/OPlague` | [Ivan-VHS/OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device, driver and compatibility evidence | Apache-2.0 |
| `ecosystem/VentuSample` | [Ivan-VHS/VentuSample](https://github.com/Ivan-VHS/VentuSample) | C++20 audio generation and offline DSP | Apache-2.0 |

The same upstream project must appear exactly once in `.gitmodules`. Duplicate submodule links under `federation/` are forbidden. Federation metadata may refer to a repository, commit or interface, but it must not create a second checkout of that source.

## Why `projects/` is separate

The `projects/<id>` trees are committed as ordinary DAK-owned directory trees, not Git submodules. They contain local integration and compatibility material and are not byte-identical copies of the current upstream default branches. Some DAK host-workbench and release tooling still consumes these local snapshots.

Do not replace, reset or auto-synchronize these trees when updating an upstream pin. A future overlay migration must be explicit and reviewed: compare source histories, classify DAK-only changes, preserve provenance and license notices, run compatibility tests, then update consumers in the same change. Until that migration is proven, the overlay and upstream source remain separate, named layers.

## Kaskad remains a mathematical peer

[Kaskad](https://github.com/Ivan-VHS/Kaskad) is part of the six-repository experience-shell federation and ecosystem release governance, but is not a DAK code submodule. Its boundary is mathematics-first: formal definitions, claims, proof records, counterexamples, computational evidence and research publications. DAK/Reaper may consume explicitly versioned mathematical artifacts; they must not turn Kaskad into an OS component, hardware monitor, driver, general-purpose language or privileged runtime.

Pytyliki's bounded Kaskad K3 utility is a separate implementation artifact with its own exact numeric domain and provenance. It does not make the Kaskad research corpus a Pytyliki dependency.

## Reproducible checkout

Fresh clone:

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
python tools/federate_repositories.py validate
python tools/federate_repositories.py status --json
```

Existing checkout:

```sh
git submodule sync --recursive
git submodule update --init --recursive
python tools/federate_repositories.py validate
python tools/federate_repositories.py status
```

The validator requires exact agreement among the v2 registry, `.gitmodules` and Git mode-160000 entries. It also verifies that every local overlay remains a normal DAK tree rather than a submodule. `sync` initializes only the exact commits recorded by the superproject; it never uses `--remote` and refuses to update a dirty initialized submodule.

## Integration contracts and release gates

Use the following order when creating a cross-repository connection:

1. Stable repository and artifact identity, exact commit and license/provenance.
2. Versioned data schemas and bounded reports (JSON/ HARW where an agreed contract exists).
3. Narrow C ABI for explicitly selected synchronous native operations.
4. IPC only after the process model, capabilities, quotas, cancellation, authorization and audit boundaries are implemented.

A policy adapter, schema, catalogue entry or initialized submodule is not evidence of a production service. Preserve the existing maturity states and require consumer implementation, tests and runtime evidence before promoting an integration edge.

The six-shell federation tests all six Reaper experience-shell contracts against an exact Reaper reference-runtime revision. For the DAK shell, CI checks out the workflow's own DAK source revision; the other peer shells are pinned by immutable commit SHA. This avoids a self-referential DAK commit pin while keeping every external input reproducible. The workflow does not claim native-backend parity or kernel enforcement.

A stable ecosystem release additionally requires all six repositories, required CI checks, accepted migration evidence, compatible version contracts, and the release orchestrator's independent gates. Until those checks pass on the candidate revision, the result is an audit/candidate—not a stable release.

## Ownership and safety invariants

- Upstream repositories keep independent histories, maintainers, licenses and release cadence.
- `ecosystem/` is the only upstream source-checkout root in DAK.
- `projects/` contains local overlays; no silent mirror or overwrite behavior is allowed.
- `federation/` is metadata and contracts only; no duplicate source submodules.
- No imported project content is automatically built, loaded, launched or executed by the federation synchronizer.
- Reaper user-space policy does not grant kernel, driver, administrator or ambient FFI authority.
- Pytyliki and OPlague hardware inspection is read-only; VentuSample remains offline-first.
- Kaskad mathematical claims distinguish formal proof, reviewed proof, computational support and open counterexample.
- Every external source reference is immutable and license-attributed; a checksum is integrity evidence, not publisher authenticity.
- A source pin, CI policy pass or successful local adapter test is not a claim that DAK is a complete installable operating system.

## Operational entry points

- Registry: `federation/repositories.v2.json`
- Validator: `tools/federate_repositories.py`
- Registry tests: `tests/test_repository_federation.py`
- Upstream shell snapshot: `federation/experience-shell-federation.v2.json`
- Release policy: `federation/ivhs-release-policy.v1.json`
