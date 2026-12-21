# Eight-repository ecosystem mesh

**Status:** contract inventory and integration-governance baseline  
**Canonical registry:** \`federation/ivan-vhs-ecosystem-mesh.v1.json\`  
**Schema:** \`schemas/ivan-vhs-ecosystem-mesh.v1.schema.json\`  
**Validator:** \`python tools/validate_ecosystem_mesh.py --json\`

## Purpose

DAK coordinates the Ivan-VHS ecosystem without taking ownership of specialist implementations. The mesh makes repository responsibility, provenance, exchange contracts, maturity and security boundaries explicit. It complements rather than replaces the source repositories, their build systems or the four-peer source-pin graph in \`federation/integration-graph.v1.json\`.

The mesh intentionally separates three source classes:

1. **DAK coordinator** — the current DAK checkout owns operating-system policy, kernel/user-space boundaries, MORA, Portal, package composition and release coordination.
2. **Four integrated source snapshots** — Reaper, Pytyliki, OPlague and VentuSample are represented by the DAK \`projects/<name>/\` snapshots. Their exact revisions continue to come from \`federation/integration-graph.v1.json\`; the mesh does not silently advance them.
3. **Three external reference peers** — Kaskad, Ynifed and MEMENTO are linked through their published documents and peer profiles. They are not added as submodules, build inputs or runtime dependencies by this change.

The separate \`ecosystem/\` and \`federation/\` Git submodule checkouts remain governed by \`federation/repositories.v1.json\`. Their pins are not interchangeable with the DAK \`projects/\` snapshot pins.

## Ownership map

| Repository | Canonical responsibility | DAK integration boundary |
|---|---|---|
| DAK | OS foundation, security boundaries, MORA and release coordination | Coordinator and enforcement owner |
| Reaper | Language semantics, compiler, Typed IR, verifier, reference VM and policy contracts | User-space policy/toolchain; no implicit kernel authority |
| Pytyliki | Native C11 mechanisms, diagnostics, processor and memory evidence | Explicit versioned ABI; read-only host inspection |
| OPlague | Device/driver package inspection, provenance and GPU evidence | Bounded read-only evidence; no driver/device mutation |
| VentuSample | Audio generation, offline DSP, WAV/MIDI and pack/render metadata | Offline user-space processing; real-time audio needs a separate DAK service contract |
| Kaskad | Mathematical definitions, claims, axioms, proofs and reference vectors | Stable proof references and vectors; no product runtime dependency |
| Ynifed | Decision snapshots, alternatives, temporal graph and audit trail | Explicit local context handoff; runtime not certified |
| MEMENTO | RIFT workspace, typed stickers, lifecycle, recovery and outbox | Explicit local artifact/MORA handoff; runtime not certified |

A peer's ownership is preserved: DAK consumes published interfaces or evidence and does not copy a peer's private implementation into its own canonical domain.

## Current integration maturity

Maturity describes the exact edge, not the general quality of a repository.

| Edge | Current status | What is established |
|---|---|---|
| Pytyliki → Reaper C ABI v1 | Implemented interoperability | Explicit trusted library path, ABI check and bounded caller-owned buffers |
| OPlague → Reaper device snapshot v1 | Implemented interoperability | Read-only JSON evidence and consumer validation |
| DAK → Reaper hardware inventory v1 | Implemented interoperability | Bounded read-only inventory export and consumer audit |
| OPlague → DAK GPU telemetry v1 | Policy adapter only | Normalized adapter exists; trusted ingest and publisher/build attestation are still required |
| VentuSample → Reaper pack v1 | Specified only | Keep this conservative until consumer conformance is verified on the declared revisions |
| Reaper → DAK system service contract v1 | Specified only | Manifest is a contract; executable handlers and compiler support are not implied |
| Pytyliki → DAK diagnostic profile v1 | Planned | No DAK native service adapter is claimed |
| OPlague → DAK device evidence v1 | Planned | No DAK native ingest or driver service is claimed |
| Kaskad → DAK mathematical reference v1 | Documentation reference only | Mathematical provenance and references only |
| Ynifed → DAK context handoff | Specified, not runtime-certified | No adapter pair or runtime conformance is claimed |
| MEMENTO → DAK RIFT workspace | Specified, not runtime-certified | No adapter pair or runtime conformance is claimed |

The mesh registry and validator deliberately reject status inflation. A schema, document, source pin or producer-only export is not sufficient evidence for a working producer/consumer integration.

## Dependency and safety invariants

- Peer repositories remain independently versioned and authoritative for their own implementations, schemas, tests, licenses and releases.
- Cross-repository runtime dependencies are not introduced by the mesh.
- Peer builds and peer execution are disabled by default. A user-selected, reviewed workflow is required to build or invoke a tool.
- Kernel code never loads peer application code. User-space contracts do not grant kernel, administrator or driver privileges.
- Device inspection remains read-only; unsupported hardware readings remain unknown rather than fabricated.
- Audio generation and DSP remain VentuSample-owned and offline by default. Real-time callbacks and audio-device access require a separate DAK-owned design and review.
- Kaskad proof status and mathematical claims remain Kaskad-owned.
- Ynifed decisions and audit history remain Ynifed-owned. MEMENTO sticker state, history, recovery and outbox remain MEMENTO-owned.
- Missing, stale, malformed or unavailable peers must yield an explicit unavailable/error state, not a partial privileged action.
- Changes to pins require exact-revision conformance, license/provenance review and the normal DAK release workflow.

## Consolidation sequence

The SJD consolidation blueprint is applied incrementally:

1. **Inventory and ownership:** maintain this eight-repository catalogue and the source-pin manifest; record each module's owner and evidence.
2. **Contracts first:** validate schemas, ABI versions, error/status vocabulary, bounds and provenance before moving behavior.
3. **Shared foundation:** centralize only genuinely shared contracts and validators. Keep specialist libraries and domain logic in their owning repositories.
4. **Wave 1 — safe evidence and tooling:** read-only diagnostics, inventory, package metadata and deterministic reference vectors.
5. **Wave 2 — stable libraries and adapters:** verify existing C ABI and JSON adapters on exact source revisions; add negative and limit cases.
6. **Wave 3 — system-policy integration:** only after the DAK process, capability and service boundaries are implemented and tested.
7. **Wave 4 — workbenches and release:** add MORA projections and release packaging only when the source, adapter, tests, license and recovery path are all verified.

Do not flatten repositories into a single directory tree or duplicate code merely to make the graph look more connected. Keep changes small, independently testable and reversible.

## Verification

Run the mesh checks from the DAK repository root:

\`\`\`sh
python tools/validate_ecosystem_mesh.py --json
python -m unittest tests.test_ecosystem_mesh -v
\`\`\`

The validator checks repository identity, exact source classes, the DAK snapshot-pin manifest, approved local evidence files, peer profile URLs, edge endpoints, maturity labels and no-auto-execution rules. It does not fetch remote peers or claim that an external runtime path is available.

The existing integration checks remain necessary:

\`\`\`sh
node --test tests/ecosystem-federation.test.mjs
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py status --json
\`\`\`

A passing mesh check proves registry consistency only. It does not prove a complete kernel service, a bootable user session, a trusted telemetry pipeline or runtime interoperability for an edge still marked planned/specified.
