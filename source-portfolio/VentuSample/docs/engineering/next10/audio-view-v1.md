# NEXT-10 — VentuSample Studio audio view v1

## Known / Inferred / Unknown

**Known**
- The existing audio shell defines generator, sample, arrangement, plugin, routing, spectrum, mastering, preset, offline render queue, telemetry and settings screens.

**Boundary**
- The GUI must never be called from an audio callback. DSP remains in the existing audio engine; file I/O, UI, network and rendering stay in the appropriate offline/worker paths.

**Unknown**
- The native toolkit and exact renderer path exercised in every supported deployment.
- Whether platform accessibility APIs and full input routing are available on all targets.
- No pixel-level or end-to-end host integration is claimed by a semantic Reaper view model.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect audio shell and callback contracts | Confirm existing page and effect boundaries | Page capability table and audio callback admission tests | Preserve DSP ownership | High | Verified |
| 2 | Add semantic audio-studio view tree | Provide stable UI panel/inspector/timeline roles | Twelve pages and twelve view nodes | No duplicate DSP code | High | Implemented |
| 3 | Verify view navigation against audio capabilities | Prevent screen-to-service privilege drift | Reaper tests compare page validity and capability | Runtime invocation pending | High | Written; not run |
| 4 | Connect sample browser and arrangement host | Render source list and timeline as native controls | Host event tests for selection and region editing | File operations stay in owned host service | Medium | Predicted |
| 5 | Connect generator and routing panels | Keep generator and graph semantics in VentuSample | Deterministic recipe/graph fixtures | No UI-thread DSP | High | Predicted |
| 6 | Implement offline render queue presentation | Use bounded render-job and approval contracts | Queue transitions and destination-negative tests | No implicit external destination | High | Predicted |
| 7 | Verify plugin safety and callback separation | Prevent GUI and blocking operations in callbacks | Negative callback tests and plugin contract suite | Do not infer realtime support for unverified plugins | High | Predicted |
| 8 | Add accessibility and keyboard control | Expose timeline, matrix and meters accessibly | Keyboard and screen-reader test plan | Audio toolkit APIs unknown | Medium | Predicted |
| 9 | Run native DSP and UI integration suite | Verify no regression in audio output or timing | Existing audio/DSP suite plus Reaper view checks | Hardware audio devices may not be available | Medium | Predicted |
| 10 | Publish host-rendering maturity | Separate semantic view from finished native UI | Versioned host build/test evidence | No DAW/VST/AU claim without proof | High | Predicted |

## Current milestone

The local semantic view source and regression fixtures have been added to the task branch. A Reaper executable was not present in the current execution environment, so runtime checks are still pending; no test pass is claimed here. Native rendering and host event dispatch remain later integration stages.
