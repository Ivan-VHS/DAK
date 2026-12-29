# VentuSample — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** VentuSample  
**Primary domain:** audio source processing, DSP, musical time and deterministic offline rendering  
**Architecture mode:** domain_workbench  
**Local centre:** CrateGraph / Print Engine

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Represent production projects as versioned audio graphs and render reproducible assets from explicit inputs and seeds.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | native / mapped | src/, math/ | Numeric, sample, channel, frame and timing primitives. |
| contracts | native / mapped | schemas/, vocabulary/ | Project, graph, preset, plugin and render-receipt contracts. |
| systems | native / mapped | src/, modules/ | Chop, pocket, synthesis, routing, metering and print engines. |
| frameworks | adapted / mapped | modules/, automation/ | Audio graph, generator and offline-render lifecycle. |
| subroutines | native / mapped | automation/, integrations/ | Non-destructive transforms, analysis and pack assembly. |
| applications | adapted / planned | — | User-facing generation/editing surface over the audio API. |
| tools | native / mapped | tools/, scripts/ | Asset inspection, rendering and domain validation tools. |
| design | adapted / mapped | design-system/, assets/ | Audio workflow tokens, meters, waveforms and accessibility. |
| coordination | adapted / mapped | automation/, integrations/ | Render queue and project coordination. |
| flagship | adapted / planned | — | Production workbench assembled from canonical audio services. |
| delivery | native / mapped | CMakeLists.txt, tests/, schemas/ | Build, DSP fixtures, deterministic render verification and packaging. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Reaper — incoming, candidate:** Optional automation/expression contracts; audio semantics remain local
- **Pytyliki — incoming, candidate:** Generic CPU/SIMD and memory primitives only via explicit ABI and parity gates
- **Pytyliki — outgoing, candidate:** Optional host capability profile for render planning
- **Kaskad — incoming, candidate:** Exact numeric reference vectors and independent checks
- **DAK — incoming, candidate:** Future platform ABI/service declarations only
- **SAM — incoming, candidate:** Deterministic build and release evidence patterns
- **Ynifed — outgoing, candidate:** Optional session and render decision receipts
- **OPlague — incoming, candidate:** Read-only device inventory may supply platform evidence for future device-aware render profiles; no device mutation or DSP is transferred.
- **MEMENTO — incoming, candidate:** Optional task/reminder references for render queues and pack delivery; render state remains canonical in VentuSample.
- **Kungen — outgoing, reference_only:** Audio assets may be provided as authored lesson resources when explicitly requested; no curriculum dependency is introduced.
## Local guardrails

- VentuSample owns audio and DSP algorithms across the portfolio.
- Offline deterministic rendering is the reference lane.
- Real-time callbacks must remain bounded, allocation-free and non-blocking where present.
- Offline contracts do not imply live device, driver, VST or AU support.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
