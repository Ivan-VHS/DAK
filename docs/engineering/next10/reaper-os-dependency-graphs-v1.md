# NEXT-10 — Reaper OS Desktop/Mobile dependency graphs v1

**Task:** integrate the two dependency graphs and repository-source plan into DAK.  
**Branch:** `feat/dak-desktop-mobile-dependency-graphs-v1`.  
**Base:** `main` at `00a0f2e241122d97a14eb185922f0cbd0e3ea351`.

## Known / Inferred / Unknown

**Known**
- DAK already has a Repository OS ontology that separates Engineering Repositories from Package Repositories.
- Active package repositories are deliberately empty; the APT reference driver remains specified, not implemented.
- The package manager already validates package identity, ABI, architecture, dependencies, signature state and capability requests, but it returns plan-only decisions.
- DAK's boot foundation is Stage 1; native process/session enforcement, writable filesystem, QUIC/RMSP and Desktop/Mobile service sessions are not complete.
- Reaper policy and Pytyliki low-level mechanism ownership remain separate.

**Inferred**
- The five `repo.*` sources should be registered as planned custom Package Repositories, not Engineering Repositories or active package endpoints.
- The initial package list omitted referenced prerequisites (`crypto.blake3`, `storage.snapshot_io`, `hardware.poll`, `display.viewport_stream`); these must be explicit nodes.
- Desktop and Mobile are runtime peers with asymmetric resource roles; their data flow must remain distinct from package dependency edges.

**Unknown**
- Real source URIs, package index format, signing-key provisioning and mirror topology for the five proposed sources.
- Battery threshold policy, actual hardware sensor coverage and target-specific QUIC/HAL implementations.
- Native WAL and snapshot I/O availability at the point the peer transport is introduced.

## Ten-stage horizon

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit DAK Repository OS, package manager, Reaper contract style and current platform boundaries | Exact source and schema inspection | Do not merge the package-source graph with engineering Git repositories | High | Verified |
| 2 | Normalize both graphs and complete every dependency node | Every package reference resolves; Desktop/Mobile flows have explicit producer/consumer | Preserve missing external dependencies as named nodes, not hidden strings | High | Verified |
| 3 | Add versioned graph manifest and schema | Schema references valid; unique IDs, platform roles and repository identities | Keep all five sources specified-only; no invented URLs | High | Added in branch |
| 4 | Add Reaper policy functions and graph contract tests | Reaper source and tests pass syntax checks | Reaper engine differences; keep bounded list-based algorithms | Medium | Added in branch |
| 5 | Add DAG/source validator and negative fixtures | Reject unknown nodes, duplicate identities and cycles | Avoid checking only the declared DAG without required edges | High | Added in branch |
| 6 | Reconcile Repository OS planned package sources and documentation | Five sources appear in planned set; active package repository list remains empty | Prevent duplicate repository registries | High | Added in branch |
| 7 | Run Node, Reaper tree-walk and Reaper VM CI | All graph tests pass on the pinned toolchain | Correct only evidence-backed failures | Medium | Ready |
| 8 | Define the authenticated Desktop/Mobile RMSP transport and peer/session ABI | Requires DABI64, process identities, QUIC, capabilities and key lifecycle | Blocked by native OS prerequisites | Low | Predicted |
| 9 | Implement WAL-backed outbox, ACK replay, snapshots and mutation CRDT semantics | Fault injection for lost ACKs, duplicate/reordered deltas and process restart | Keep BLAKE3 WAL frame checksums distinct from Repository OS SHA-256 artifact digests | Low | Predicted |
| 10 | Implement power-aware offload, per-role HAL and UI integration | Hardware evidence for battery/throttle/link/viewport and target-specific tests | No arbitrary battery threshold; no unbounded retries or queues | Low | Predicted |

## Delivery state

The manifest, schema, Reaper policy/tests, validator, documentation and dedicated workflow are prepared on the feature branch. Runtime synchronization, network transport, durable package sources and kernel enforcement are not implemented by this change.
