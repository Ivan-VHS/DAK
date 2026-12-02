# DAK ecosystem integration

**Status reviewed:** 2026-12-01  
**Host repository:** DAK  
**Policy language owner:** Reaper

DAK is the host repository. Reaper, Pytyliki, OPlague and VentuSample are independently maintained peer repositories pinned as submodules. Kaskad is a research/evidence peer; it is not a DAK runtime dependency or a kernel subsystem.

Cloned, built, interoperable, validated by a host adapter and integrated into the running kernel are different maturity states.

## Source set and ownership

| Project | DAK relationship | Canonical responsibility | Boundary |
|---|---|---|---|
| Reaper | `projects/reaper` submodule | Language grammar, semantic core, typed IR, policy and orchestration | Language/toolchain and host policy; not the DAK kernel |
| Pytyliki | `projects/pytyliki` submodule | Native C11 compute/inspection mechanisms, bounded ABI and read-only evidence primitives | No competing application-language semantics; no implicit privileged operations |
| OPlague | `projects/oplague` submodule | Read-only device, driver-package, signature and hardware evidence | No install/remove/load/rollback execution |
| VentuSample | `projects/ventusample` submodule | Offline-first sample generation, audio workflow and product-level pack export | Not a real-time DAW or background audio service |
| Kaskad | External research reference | Mathematical/research evidence and proof-frontier records | No runtime dependency; a research merge is not kernel qualification |

## Reaper Windows compatibility backport

DAK's Reaper submodule remains based on its existing 2026-compatible revision. Rather than advancing thousands of unrelated upstream commits, DAK pins the narrowly scoped source backport `e83f55760be63c216300b03c4eacdb8aba195cf8` on the Reaper repository's `integration/dak-pinned-windows-backport-20261202` branch. It only: (1) undefines `NDEBUG` for the 15 native C test targets so Release tests execute their assertions, (2) sets `core.autocrlf=false` inside the byte-exact patch-pipeline fixture repository, and (3) serializes a Windows library path with `Path.as_posix()` in the FFI test source. No Reaper production source is changed, and no unrelated mainline history is imported. The DAK Windows application matrix is the acceptance test for this backport.

## Kaskad → Pytyliki → DAK: bounded native K3 tool

Kaskad remains the mathematical source of truth. Its strict canonical K3 integer profile has a separate C11 host implementation in the Pytyliki peer repository. DAK pins that Pytyliki revision and packages the resulting `pytyliki-k3` executable into `release/bin`.

- Kaskad source revision: `4bdd61024e8f719222d1cda4651294b9e16c23ec`.
- Pytyliki implementation: `src/k3.c`, `src/k3.h`, `src/k3_cli.c`; build target `pytyliki-k3`.
- DAK delivery: `boot/build-release-iso.sh`, host payload `duckos/release/bin/pytyliki-k3`.
- CLI operations: `parse`, `format`, `add`, `sub`, `mul`, `check`.
- Exactness boundary: signed `int64`; no arbitrary precision, K3-PAD, K3-RAW, rational arithmetic or theorem evaluation.
- License boundary: the K3 C11 adaptation retains Apache-2.0 notices and license text inside the Pytyliki submodule; the rest of Pytyliki retains its MIT repository license.

The Linux and Windows host-application workflow runs explicit K3 CLI smoke operations after the full Pytyliki CTest suite. The release builder requires the executable, copies it to the payload and runs smoke operations against the copied file before calculating payload checksums.

This is a separately runnable host command-line program delivered in the DAK release. It is **not** a kernel binary or a user process running inside DAK: Stage 1 has no user-process loader, scheduler, syscall dispatcher or filesystem. Mora does not launch this CLI automatically. Kaskad proof identifiers and proof status remain owned by Kaskad; a passing K3 CTest suite is computational conformance evidence, not mathematical proof.

Exact peer commits and license notices remain recorded in `federation/repositories.v1.json` and `federation/integration-graph.v1.json`. Preserve each source history, license and notice; do not flatten peer repositories into the kernel tree.

## Cross-repository contracts

### Pytyliki → Reaper: audio loudness report v1

- Contract ID: `pytyliki.audio-loudness.v1`.
- Producer: Pytyliki PR [#362](https://github.com/Ivan-VHS/Pytyliki/pull/362).
- Consumer: Reaper PR [#474](https://github.com/Ivan-VHS/Reaper/pull/474).
- Shared schema: `schemas/pytyliki.audio-loudness.v1.schema.json`.
- The schema files were fetched from both PR branches and compared byte-for-byte on 2026-12-01. Both are 3,772 bytes and have blob SHA `ba1cbc3c6df0b1bd02d9724167de6ad33ac11f51`.

The v1 profile is intentionally narrow: ITU-R BS.1770-5 / EBU R128, 48 kHz mono or stereo, bounded to 20,000,000 frames. The report is offline measurement metadata. It does not decode source files, modify samples, apply gain, measure true peak or prove clipping safety. Reaper's gain plan is analysis-only.

**Maturity:** schema identity is verified across the two PR branches; the producer and consumer PRs remain separate review items. Schema identity does not establish implementation correctness, passing CI or merge readiness.

VentuSample's integrated-loudness output in PR [#219](https://github.com/Ivan-VHS/VentuSample/pull/219) is a separate C++ production path. Do not assume it emits the Pytyliki report schema. Align fields and numerical semantics only through explicit fixtures and a versioned adapter.

### Reaper → Pytyliki: flow-plan descriptor v1

- Contract ID: `reaper.flow-plan.v1`.
- Semantic owner and notation profile: Reaper documentation merged in PR [#477](https://github.com/Ivan-VHS/Reaper/pull/477).
- Native descriptor validator: Pytyliki PR [#364](https://github.com/Ivan-VHS/Pytyliki/pull/364).
- Canonical documents: Reaper `docs/XENOLITH_FLOW_CONTRACT_V1.md`; Pytyliki `docs/FLOW_CONTRACT_V1.md` and `src/flow_contract.h`.

The contract aligns on the seven stage kinds, typed input/output, ownership metadata, explicit effect and capability masks, byte-based source spans, DAG/reachability rules and bounded step/memory budgets. Pytyliki validates caller-owned descriptors only.

XENOLITH remains an expressive design notation under Reaper grammar ownership. This contract does **not** add a XENOLITH lexer/parser, `.xen` executable source, automatic Reaper IR lowering, a borrow checker or plan execution. A passing descriptor validator is not authorization to execute an operation.

### Computation-model crosswalk

- Reaper language and semantic model: PR [#475](https://github.com/Ivan-VHS/Reaper/pull/475).
- Pytyliki native mechanism crosswalk: PR [#363](https://github.com/Ivan-VHS/Pytyliki/pull/363).

The intended split is Reaper ownership of language semantics, graph meaning, policy and orchestration, with Pytyliki providing bounded native mechanisms behind explicit contracts. These PRs remain drafts. Do not introduce fifteen competing grammars or claim complete effect inference, general FSM proof, WCET certification, distributed quorum or rewrite proofs.

## Workstream integration status

| Workstream | Repository records | Current integration boundary |
|---|---|---|
| Reaper language/toolchain | Issue [#467](https://github.com/Ivan-VHS/Reaper/issues/467), PRs [#470](https://github.com/Ivan-VHS/Reaper/pull/470), [#473](https://github.com/Ivan-VHS/Reaper/pull/473), [#476](https://github.com/Ivan-VHS/Reaper/pull/476) | Semantic Core v1 and XENOLITH docs are merged. The content-addressed cache in #476 covers the current single-source native C17 build only. Transitive dependency invalidation, workspace cache, full LSP/DAP and profiling acceptance remain under #467. Python reference execution is not native compiler parity. |
| Pytyliki embedded workbench | Issue [#355](https://github.com/Ivan-VHS/Pytyliki/issues/355), PRs [#354](https://github.com/Ivan-VHS/Pytyliki/pull/354), [#358](https://github.com/Ivan-VHS/Pytyliki/pull/358), [#359](https://github.com/Ivan-VHS/Pytyliki/pull/359) | Target-profile validation, safe masked register updates and virtual flash programming are separate slices. Virtual target first; no physical flash/fuse write, voltage control, or hardware qualification is implied. |
| OPlague maintenance evidence | Issue [#262](https://github.com/Ivan-VHS/OPlague/issues/262), PRs [#259](https://github.com/Ivan-VHS/OPlague/pull/259), [#260](https://github.com/Ivan-VHS/OPlague/pull/260), [#261](https://github.com/Ivan-VHS/OPlague/pull/261), [#264](https://github.com/Ivan-VHS/OPlague/pull/264), [#265](https://github.com/Ivan-VHS/OPlague/pull/265), [#266](https://github.com/Ivan-VHS/OPlague/pull/266) | Provenance, package-stability checks, file fingerprints and rollback evidence are evidence-only. #265 defines the boundary to a separate privileged adapter. OPlague itself remains read-only; a rollback evidence report is not an executed rollback. |
| VentuSample production audio | Issue [#221](https://github.com/Ivan-VHS/VentuSample/issues/221), PRs [#216](https://github.com/Ivan-VHS/VentuSample/pull/216), [#217](https://github.com/Ivan-VHS/VentuSample/pull/217), [#218](https://github.com/Ivan-VHS/VentuSample/pull/218), [#219](https://github.com/Ivan-VHS/VentuSample/pull/219), [#223](https://github.com/Ivan-VHS/VentuSample/pull/223), [#224](https://github.com/Ivan-VHS/VentuSample/pull/224), [#225](https://github.com/Ivan-VHS/VentuSample/pull/225) | Merged evidence, buffer validation and initial offline mastering are foundations. Seed-stream versioning, loudness integration, attack RMS and DSP ownership are separate slices. Preserve dry-render identity, manifest compatibility and the distinction between sample peak, true peak and LUFS. |
| DAK kernel and system foundation | Issue [#157](https://github.com/Ivan-VHS/DAK/issues/157), PRs [#267](https://github.com/Ivan-VHS/DAK/pull/267), [#269](https://github.com/Ivan-VHS/DAK/pull/269), [#270](https://github.com/Ivan-VHS/DAK/pull/270) | Keep Stage 1, host desktop, Reaper reference policies and native kernel enforcement distinct. Range and allocator tests require DAK-native CI. Ecosystem portfolio pilots do not establish a production OS. |
| Kaskad research evidence | PR [#151](https://github.com/Ivan-VHS/Kaskad/pull/151) | The proof-frontier/evidence pilot is merged in Kaskad. It remains a research reference, not a runtime dependency or evidence of DAK kernel correctness. |

## Merge order and acceptance gates

1. Review and merge Pytyliki #362 only after its native build/CTest and independent review pass; then revalidate and merge Reaper #474 against that exact producer schema.
2. Review Pytyliki #363 before Reaper #475. The native backend crosswalk must remain bounded and must not acquire language semantics.
3. Reaper #477 is merged documentation; review Pytyliki #364 separately. No executable XENOLITH claim until Reaper lowering, golden IR/Span vectors and runtime behavior exist.
4. Rebase embedded, OPlague and VentuSample PRs on their current repository `main`, inspect full diffs and run the native/platform-specific test matrices. Do not merge drafts, conflicting branches or changes without required checks and independent review.
5. Preserve the human-review, exact-head and branch-protection rules. Use separate reviewable PRs and squash merges only after acceptance.

## DAK build and verification boundary

`boot/build-release-iso.sh` and its workflow build/test the four host peer projects and package pinned source, licenses/notices, host tools and checksums. Host binaries are not DAK kernel binaries, and the Stage 1 kernel does not launch them.

```sh
git submodule update --init --recursive
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py status --json
npm run validate:ecosystem
npm test
```

The Node check verifies exact pin agreement, source/license paths, workbench metadata, interface evidence, schema contract IDs and release boundaries. Existing federation validation remains responsible for Git links and `.gitmodules`.

Peer executables remain user-space programs. No automatic library loading, execution, driver installation, firmware change, clock/voltage write or device mutation is permitted. Native libraries are called only through explicitly trusted paths. VentuSample remains offline by default; real-time audio requires a separately reviewed service.

The current Stage 1 kernel still lacks the scheduler/task lifecycle, Ring 3 address spaces, syscall dispatcher, filesystem, package manager, service supervisor and complete native desktop runtime needed to start peer workbenches inside DAK. Those runtime gates are distinct from source federation.
