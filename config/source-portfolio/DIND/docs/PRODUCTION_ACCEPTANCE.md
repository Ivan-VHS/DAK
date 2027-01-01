# Production acceptance gates

This document prevents the editor preview from being confused with a finished film-production engine. A capability moves to implemented only after code exists, to tested only after independent tests pass, and to release-verified only after repeatable target evidence exists.

## Current delivered slice

- Local-only browser launch with Python 3.10+.
- Local video, image and audio file selection.
- Project manifest import/export with DIND-owned project schema.
- Multiple timeline lanes, clips, frame-based positioning and basic clip transforms.
- Rational project frame-rate representation in the Python core.
- Browser canvas preview and real-time video-only WebM preview export when supported by the browser.

Known limits: imported media is not embedded into the project file; source media must be relinked after moving a project. The preview exporter records the canvas only and does not mux sound. The editor does not yet provide a native codec, render queue, GPU compositor, ACES/OCIO transform, or 8K master output.

## Required production gates

| Capability | Acceptance criteria before claiming delivery |
|---|---|
| Native media engine | Deterministic demux/decode, seek accuracy, media probing, cancellation and corrupt-file recovery on supported platforms |
| NLE timeline | Ripple/roll/slip edits, trims, nested sequences, track routing, undo/redo, autosave recovery and large-project stress tests |
| Frame evaluation | Integer frame clock, rational rate conversion, deterministic keyframe interpolation and no accumulated floating-point drift |
| 2D animation | Exposure sheets, held frames, onion skin, drawing layers, cel management, palette/line-art controls and per-frame export tests |
| 3D / CGI | Scene graph, mesh/material import, camera model, animation curves, shading, resource lifetime and deterministic offline render evidence |
| VFX compositor | Typed node graph, premultiplied-alpha rules, color-space metadata, masks, mattes, temporal nodes and bounded memory behavior |
| Camera / tracking | Lens metadata, feature tracking, solve residual reports, stabilization and reviewable virtual-camera tracks |
| Simulation | Fixed-step solver contracts, determinism policy, cache invalidation and stability tests for particles, cloth, fluids and rigid bodies |
| Color pipeline | Explicit working/display spaces, OCIO configuration provenance, ACES transform tests, HDR metadata and monitor/output verification |
| Export / mastering | Real codec backends, audio mux, container validation, render resume, checksums, delivery presets and independent playback validation |
| High resolution | Sustained 4K/8K render tests on qualified hardware, peak-memory budgets, tile/strip rendering and failure recovery |
| Production packaging | Reproducible release builds, signed artifacts where configured, SBOM/license review and clean-machine smoke tests |

## Exit criteria

A release candidate must have a declared platform/codec/GPU support matrix, no unresolved crash or data-loss defects in the supported path, project round-trip fixtures, cancellation and recovery tests, render checksums, representative visual review, explicit feature maturity labels, green CI evidence and an auditable release decision.
