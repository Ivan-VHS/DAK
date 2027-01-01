# DIND ecosystem integration matrix

DIND owns the video-editing workflow. Peer repositories remain owners of their own domains. Integration means consuming a published contract, artifact or executable adapter — not copying private source files into DIND.

| Repository | What DIND uses | Boundary | DIND status |
|---|---|---|---|
| [DAK / Duck](https://github.com/Ivan-VHS/DAK) | Mora app discovery, theme tokens and future Duck video/GPU capability contracts | Duck owns OS, kernel, drivers and platform authority | Mora manifest prepared; host launch not yet connected |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | .rpr automation and pure timeline/render-job calculations through the one canonical Reaper compiler | Reaper owns grammar, semantic core, IR and runtime | Example script supplied; compiler bridge not connected |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Read-only CPU, memory, ISA and bounded benchmark report | Pytyliki owns processor probing and measurement | Versioned import mapping; no runtime adapter |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | WAV stems and deterministic sound-pack/export provenance | VentuSample alone owns audio DSP and multitrack engine | File-exchange contract; no shared-process bridge |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device inventory and device-status evidence | OPlague owns device/driver inspection; DIND cannot mutate drivers | Snapshot mapping; no device operations |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Exact/reproducible computational evidence for timebase and render regression runs | A finite test is evidence for tested inputs, not a proof of overall quality | Evidence envelope mapping |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Deterministic frame/pose clip interchange and asset validation patterns | Potreby owns its game and fighter data | Motion mapping; no fighter assets copied |
| [SAM](https://github.com/Ivan-VHS/SAM) | Fail-closed CI/release decision policy and auditable gate model | SAM owns merge eligibility and the sole GitHub auto-merge actuator | Policy mapping; no actuator connected |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Curriculum progression, observable quality checks and offline handbook structure | Only the learning/publishing pattern is reused | Studio Academy content model |

## Contract locations

- repository-mesh.v1.json is the machine-readable inventory.
- mora-app.json is shaped to the current Duck/Mora app manifest.
- reaper/dind_pipeline.rpr uses the documented Reaper reference syntax subset.
- The pytyliki, oplag, kaskad, potreby, ventusample, sam and kungen subfolders define the remaining boundaries.

## What is not claimed

No DIND adapter currently calls a peer repository at runtime. No peer source tree has been vendored. Browser preview does not provide native GPU rendering, ACES/DI, full VFX, audio mixing, tracking, simulation or 8K master export. Each of those capabilities needs an executable adapter, feature-specific tests and target hardware evidence before it can be marked integrated.
