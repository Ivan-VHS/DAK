# Dak ecosystem integration

Dak is the host repository; four independently maintained peer repositories are pinned as submodules. Cloned, built, interoperable and integrated into the running kernel are different states.

## Source set

| Peer | Path | License | Runtime role |
|---|---|---|---|
| Reaper | \`projects/reaper\` | Apache-2.0 | Language/toolchain and policy contracts; user-space only |
| Pytyliki | \`projects/pytyliki\` | MIT | C11 compute/inspection ABI and read-only host evidence |
| OPlague | \`projects/oplague\` | Apache-2.0 | Read-only device, driver-package and GPU telemetry evidence |
| VentuSample | \`projects/ventusample\` | Apache-2.0 | Offline-first C++20/C11 audio and DSP |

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

## Interface maturity

| Producer → consumer | Contract | Status |
|---|---|---|
| Pytyliki → Reaper | C ABI v1 | Working host interop; explicit absolute library path and ABI-version check |
| OPlague → Reaper | Device snapshot v1 | Working read-only validation/comparison |
| Dak → Reaper | Hardware inventory v1 | Working read-only host inventory audit |
| OPlague → Dak | GPU telemetry v1 | Reaper policy adapter only; trusted JSON ingest still required |
| VentuSample → Reaper | Pack manifest v1 | Specified metadata-only exchange; Reaper consumer not implemented |

The Reaper user-space GPU adapter reads explicit OPlague v1 snapshot files or supplied records, validates bounded fields and the canonical digest, and preserves unknown values. SHA-256 is integrity checking, not publisher authentication. The separate DuckOS Reaper policy bridge accepts only normalized records; trusted DuckOS native ingestion, publisher/build provenance and hardware providers remain pending.

The Reaper pack-v1 consumer is metadata-only: it validates safe filenames and schema cardinality, derives 22 normalized descriptors and compares manifests. It never opens WAV data, executes DSP or starts real-time audio. Pack v2 remains a separate unsupported contract.

VentuSample pack-v1 remains \`specified_only\`: a schema and integration document do not prove a consumer implementation.

## Build and verification

\`boot/build-release-iso.sh\` and its workflow build/test the four host projects and package source, licenses/notices, host tools and checksums. Host binaries are not Dak kernel binaries, and the Stage 1 kernel does not launch them.

\`\`\`sh
git submodule update --init --recursive
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py status --json
npm run validate:ecosystem
npm test
\`\`\`

The Node check verifies exact pin agreement, source/license paths, workbench metadata, interface evidence, schema contract IDs and release boundaries. Existing federation validation remains responsible for Git links and \`.gitmodules\`.

## Runtime and security boundary

Peer executables remain user-space programs. No automatic library loading, execution, driver installation, firmware change, clock/voltage write or device mutation is permitted. Native libraries are called only through explicitly trusted paths. VentuSample remains offline by default; real-time audio needs a separately reviewed service.

The current Stage 1 kernel still lacks the scheduler/task lifecycle, Ring 3 address spaces, syscall dispatcher, filesystem, package manager, service supervisor and complete native desktop runtime needed to start peer workbenches inside Dak. Those runtime gates are distinct from source federation.
