# Repository OS v1 — lifecycle ontology and trust contract

**Contract:** ivan-vhs.repository-os.v1  
**Record schema:** schemas/repository-os.v1.schema.json  
**Federation registry:** federation/repository-os.v1.json  
**Status:** specified architecture. This document does not claim that a package manager or Repository OS service is already running in the DAK kernel.

Repository OS is the versioned control model for the lifecycle of software entities across the Ivan-VHS software ecosystem. DAK hosts the first canonical contract because it is the distribution and recovery consumer and already owns the shared federation and report-envelope contracts. This is a hosting decision, not a claim that a separate Repository OS repository exists.

## 1. Two repository domains, one ontology

| Domain | Holds | Owns |
|---|---|---|
| Engineering Repository | Git revisions, source, docs, tests, RFCs, project contracts and build definitions | Engineering truth and source provenance |
| Package Repository | Package versions, artifacts, indexes, signatures, mirrors, immutable snapshots and channels | Distribution state and installable or content-addressed payloads |

The domains share identity, evidence and provenance records, but not storage semantics. A Git commit is not a package artifact. An artifact is not an Engineering Repository. A package index does not establish publisher trust.

## 2. Canonical entities

- EngineeringRepository — stable project identity, canonical repository URL, default branch, license and domain.
- Build — source revision, builder identity, environment digest, declared materials, outputs and reproducibility status.
- Package — logical product or content unit, independent of a particular release.
- PackageVersion — immutable versioned realization with architecture, ABI and dependency metadata.
- Artifact — exact bytes, media type, size, role and SHA-256 digest.
- PackageRepository — distribution endpoint, format driver and trust/freshness policy.
- Mirror — a separately identified upstream/downstream repository relationship with explicit sync mode, compared snapshot identities and divergence evidence.
- RepositoryIndex — structured package catalog with digest, format, architecture and component scope.
- SigningKey and Signature — public-key identity and detached signature evidence. Private key material is never stored in Repository OS records.
- Evidence — a bounded, source-attributed claim with method, result, observation time and limitations.
- Snapshot — immutable, content-addressed view of a package repository at a specific generation.
- Channel — mutable pointer to a verified snapshot, such as stable, beta or nightly.
- Publication — auditable transaction that moves a candidate snapshot from staging to published state.

Every durable record has a stable identifier, schema version, explicit state, provenance and typed relations. Relations include depends_on, pre_depends_on, conflicts_with, breaks, provides, replaces, built_from, derived_from, published_to, indexed_by, signed_by, parent_snapshot, promoted_to, mirrors, mirrored_from and compared_against.

## 3. Lifecycle and state transitions

Source/Git revision → Build → PackageVersion → Artifact → Publication staging → Signature/attestation → RepositoryIndex → Snapshot → Channel promotion.

A stage cannot silently skip a required predecessor. A package version records source/build lineage. An index refers to exact artifact identities and hashes. A snapshot freezes the index set, artifact set, policy identity and parent relation.

States are intentionally separate from capability maturity: planned, specified, staged, verified, published, active, revoked, expired, failed, superseded, rolled_back and not_applicable. Documentation alone establishes specified, never implemented.

## 4. Evidence, hashes and snapshot identity

Repository OS uses SHA-256 for byte identity and RFC 8785 JSON Canonicalization Scheme (JCS) for canonical JSON metadata. Hash inputs are domain-separated.

- content_hash: SHA-256 over a canonical, bytewise-sorted inventory of artifact IDs, sizes and artifact SHA-256 digests.
- metadata_hash: SHA-256 over the canonical snapshot descriptor, excluding metadata_hash itself, detached signatures and transport-only fields.
- parent_snapshot: the exact preceding snapshot ID, or null for the first snapshot.
- generation: strictly increasing within one Package Repository.
- valid_until: freshness boundary when the format and repository policy provide one.

A detached signature covers the contract ID, repository ID, snapshot ID, generation, content_hash, metadata_hash and validity interval. This avoids circular hashing. Recomputing hashes establishes integrity; verifying a signature against an explicitly trusted, valid and non-revoked key establishes authenticity under that trust policy. Neither proves that software is safe.

Snapshot identity is stable and independent of channel pointers: it is derived from a domain-separated canonical descriptor containing repository ID, generation, content_hash and metadata_hash. Snapshots and referenced artifacts are immutable after publication. Content-addressed storage may deduplicate identical blobs, but it may not mutate a published object. A parent link is history, not a trust shortcut: every child passes its own verification policy.

## 5. APT reference driver v1

APT is the first reference package-repository format. The intended verification chain is:

Trusted keyring + per-source Signed-By policy → signed InRelease (or Release + Release.gpg) → SHA-256-verified Packages/Sources indexes → SHA-256-verified package artifact.

The driver must:
1. Parse source definitions and record exact URI, suite/codename, components and architectures.
2. Verify InRelease, or Release plus detached Release.gpg, with an explicitly selected system OpenPGP verifier and keyring.
3. Apply Signed-By as a per-source key restriction; never import a key merely because a repository advertises it.
4. Check Release Date, Valid-Until, suite/codename, architecture and component scope. Expired, future-dated, replayed or downgraded metadata must fail or remain indeterminate, never silently pass.
5. Verify SHA-256 and declared size for every selected index, then verify package-file size and SHA-256 against its Packages entry.
6. Prefer by-hash index paths when Acquire-By-Hash: yes is advertised and supported.
7. Emit source-attributed evidence and preserve unsupported fields as unknown rather than guessing.

Security distinction: Acquire-By-Hash makes index retrieval content-addressed and helps prevent mirror/index race inconsistencies. It does not by itself stop replay or downgrade. Freshness requires date/expiry checks; anti-downgrade requires a separate accepted-generation/snapshot policy and an explicit rule for authorized rollback. APT's signed Release chain authenticates index hashes; the index carries package hashes. Do not misdescribe this as a separate maintainer signature on every .deb.

This first driver is a verification specification. It does not yet claim a Pytyliki parser, DAK updater or published APT archive.

## 5.1 Reaper OS package-source graph

The Desktop/Mobile package-source graph is defined separately in [Reaper OS dependency graphs v1](REAPER_OS_DEPENDENCY_GRAPHS_V1.md) and `federation/reaper-os-dependency-graph.v1.json`. Its five sources (`repo.core.os`, `repo.drivers.hw`, `repo.snapshots.vault`, `repo.ui.shells`, `repo.community.ext`) are registered below as `planned_package_repositories` with status `specified` and the custom DAK package-index contract. They are not active repository endpoints: `package_repositories` remains empty until a real source URI, index format, signing trust, freshness policy, artifact store and verified client exist.

This preserves the distinction between a repository source described in an OS dependency graph and a configured, authenticated package repository. The graph's cache directories are planned locations, not proof that storage paths or repository mirrors have been provisioned.

## 6. Atomic publication and recovery

A publisher stages immutable artifacts, verifies their hashes and package metadata, generates canonical indexes, writes content-addressed/by-hash index objects, creates Release metadata, signs it, and only then atomically exposes the final Release/InRelease or repository snapshot pointer. A failed stage is not visible as a new channel state.

A channel pointer is a separate versioned object with compare-and-swap generation semantics. Promotion requires a verified snapshot and policy approval. Rollback creates a new promotion event pointing to a previously verified snapshot; it never edits or deletes intervening snapshots. A rollback to older package versions requires explicit authorization and a recorded anti-downgrade exception.

DAK's target is hybrid: ordinary versioned packages for applications and immutable system images/snapshots for the kernel and base system. Activation must be a recoverable transaction with a known-good boot target and post-activation health gate. This depends on filesystem, boot-slot, service and package-manager capabilities not provided by the current Stage 1 kernel.

## 7. Six Repository OS subsystems

1. Repository Kernel — canonical entity identity, schema/version registry, relation vocabulary and legal lifecycle transitions. It owns the ontology, not package execution.
2. Knowledge Engine — provenance graph, evidence index, history, snapshot lineage, deterministic diffs and cross-source claim resolution.
3. Infrastructure Engine — Git adapters, package-repository drivers, index readers, artifact stores, mirrors and transport boundaries.
4. Verification Engine — bounded parsing, digest/signature/freshness checks, dependency and conflict analysis, ABI/license/policy compatibility and negative evidence.
5. Execution & Recovery — separately authorized staging/publication transactions, compare-and-swap channel promotion, system snapshot activation, health gates and rollback records.
6. Universe Engine — cross-repository dependency and contract compatibility, build/source lineage, schema/API/ABI drift and ecosystem-wide impact analysis.

These are logical ownership boundaries first. They do not imply six running services or kernel components today. The DAK Stage 1 kernel lacks the filesystem, service supervisor and transaction substrate required for the Execution & Recovery path.

The adapter paths in the federation registry are declarative until each companion PR is reviewed and merged. Only then should DAK advance the corresponding exact submodule pins and require those adapter files in its federated checkout. This keeps source provenance and review order explicit.

## 8. Ownership across repositories

| Project | Repository OS responsibility | Does not own |
|---|---|---|
| DAK | Distribution, repository trust policy, builder integration, snapshot activation and recovery | Reaper language semantics or peer source implementations |
| Pytyliki | Read-only scanning, metadata parsing, hash/signature checks, dependency graph, snapshot and mirror evidence | Package installation, key enrollment, repository publication |
| Reaper | Package Knowledge IR, semantic constraints, typed Plan IR and policy verification | Network scanning, hashing payload bytes, privileged host execution |
| OPlague | Driver-package and device evidence adapter | Driver installation, loading, removal or rollback execution |
| VentuSample | Offline audio-content package/artifact adapter with reproducibility provenance | OS dependency resolution or real-time audio services |

Kaskad remains outside this software lifecycle federation: its project contract defines an independent mathematical research corpus, not an OS or software-product runtime.

## 9. Non-negotiable invariants

- Engineering and Package Repositories remain distinct entity types.
- All external input is untrusted until parsed, bounded and validated.
- Unknown, unavailable and not-checked are distinct from pass.
- A digest never substitutes for signature verification.
- A signature never substitutes for ABI, dependency, license or policy checks.
- Dependency cycles are reported as strongly connected components; each target profile decides whether a cycle is admissible.
- No package, script, driver or build step is executed by the scanner or verifier.
- Network reads, local writes, publication, channel promotion and system activation are distinct capabilities.
- Rollback is preflighted against target ABI, dependencies, data migration and bootability.
- A source checkout, schema test or signed artifact alone is not proof of a working OS integration.

## 10. Implementation gates

1. Foundation: freeze ontology, record schema, canonicalization and evidence semantics.
2. Pytyliki: bounded repository scanners, APT/YUM/custom metadata adapters, digest/signature verification, dependency graph and immutable local snapshot comparison.
3. Reaper: Package Knowledge IR and pure Plan IR validation under the independent Semantic Core; no execution claim until runtime/backend conformance exists.
4. Verification: negative fixtures for stale Release, invalid signature, wrong digest, missing artifact, duplicate package identity, dependency conflict, graph cycle, ABI mismatch and rollback denial.
5. Package infrastructure: APT driver, key rotation/revocation policy and staged atomic publisher.
6. Universe: cross-repository source/build/package/API/ABI compatibility and contract-drift detection.
7. DAK: package-manager contracts, filesystem-backed snapshot activation, health-gated update and tested rollback.

**Current maturity:** this v1 establishes the normative model and machine-readable record schema. It does not add a running package repository, APT client, package installer, DAK kernel service or executable Reaper DSL.
