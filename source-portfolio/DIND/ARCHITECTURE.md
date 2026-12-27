# DIND architecture

## Product boundary

DIND is one video and animation studio product. Its timeline, project model, editorial state, frame evaluation, visual compositing and delivery coordination belong to DIND. The application is composed as a modular monolith with explicit subsystem interfaces; external repositories remain separate domain owners.

## Studio flow

~~~text
Local ingest → media index → project/timeline graph → frame evaluator
                                             ├── 2D / motion tracks
                                             ├── camera / scene tracks
                                             ├── effect / composite graph
                                             └── audio references → VentuSample
         frame evaluator → compositor → colour/display transform → render queue
                                                        ↓
                                             delivery manifest + evidence
~~~

## Subsystem ownership

| DIND subsystem | Responsibility |
|---|---|
| Project Core | Project schema, media IDs, rational timebase, clips, tracks and interchange |
| Editorial UI | Timeline, viewer, media library, inspector, transport and keyboard interaction |
| Motion System | Exposure sheets, keyframes, animation clips, pose sampling and animation validation |
| Scene / Camera | Virtual camera, lens metadata, tracking inputs and transform tracks |
| Compositor | Layer order, masks, alpha, blending, image operators and effect graph |
| Render Coordinator | Render jobs, cancellation, progress, cache keys, checkpoints and result receipts |
| Color Management | Declared color spaces, transforms, HDR metadata and display validation |
| Delivery | Codec selection, mux, master presets, hashes and package validation |
| Integration Host | Versioned adapters to the nine peer repositories |

## Cross-repository contract rules

1. DIND never imports private source files from a peer repository.
2. Every exchange is versioned, size-bounded and validated before use.
3. Peer ownership is preserved: Reaper owns its language; VentuSample owns audio/DSP; Pytyliki owns CPU/benchmark discovery; OPlague owns device/driver inventory and lifecycle; Duck owns kernel and OS services; SAM owns merge policy and GitHub actuation.
4. Read-only evidence is not permission to mutate the host.
5. Missing, stale, malformed or ambiguous external evidence fails closed and produces a reason-coded diagnostic.
6. Integration state is explicit: specified, implemented, tested, integrated or release-verified.

## Portfolio application

- Duck / Mora: integrations/mora-app.json follows the discovered Mora application manifest shape. The local launcher is the current entrypoint; a native Mora launch adapter remains future work.
- Reaper: scripts target the single canonical .rpr language. DIND does not ship another parser or claim that the example is already executed by a connected Reaper runtime.
- Pytyliki: optional hardware facts are imported from pytyliki.report.v1. DIND does not silently tune CPU affinity or alter host settings.
- VentuSample: DIND references WAV outputs and manifest provenance. Audio synthesis, DSP, multitrack routing and audio export remain in VentuSample.
- OPlague: device snapshots are read-only evidence. DIND never stages or installs drivers.
- Kaskad: render and timebase tests may be recorded as computational evidence with explicit precision and provenance. A finite run is not a proof of visual correctness.
- Potreby: motion manifests map into dind.motion-clip.v1. The source distinguishes deterministic rig/vector clips from finished artist-authored raster sheets; DIND preserves that distinction.
- SAM: release eligibility follows a fail-closed evidence model. SAM remains the only external merge actuator; DIND does not bypass protections.
- Kungen: DIND Studio Academy uses curriculum progression, observable learning outcomes and handbook publishing patterns. No unrelated karate content is imported.

## Delivered foundation versus target architecture

The current code provides a local browser editor slice, basic clip/timeline management, project JSON interchange, rational-timebase primitives, a project validator and a video-only canvas preview exporter. The native render engine, production codec path, ACES/DI, advanced VFX, simulation, 3D rendering, camera solving, audio mux and 8K mastering remain target capabilities.

See docs/INTEGRATION_MATRIX.md and docs/PRODUCTION_ACCEPTANCE.md.
