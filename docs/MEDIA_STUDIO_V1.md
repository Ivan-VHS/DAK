# DAK Media Studio v1

**Owner:** DAK / Mora  
**Audio owner:** VentuSample  
**Video-production planning owner:** DIND  
**Automation language:** Reaper  
**Status:** browser-local editing vertical slice; host rendering and native media adapters are not yet connected.

## Product shape

Media Studio adds one integrated creative workspace to the existing Mora application catalogue. It is not a second desktop shell and it does not move audio DSP out of VentuSample.

- **Media Browser:** user-selected local video, audio and image files; filename/type/size and metadata available from the browser.
- **Preview Deck:** image preview and HTML media playback when the browser can decode the chosen file.
- **Timeline:** video, audio and overlay tracks; clip placement, split/delete, markers, playhead, zoom, transform metadata, speed value and transition descriptors.
- **Project:** versioned JSON document. Source media stays outside the project and must be selected again after reopening it.
- **Inspector:** profile dimensions/FPS, clip scale/rotation/opacity/speed and incoming transition descriptor.
- **Delivery:** validated container/codec/profile/bitrate export plan, saved separately as JSON.

## Repository ownership

| Repository | Contribution | Boundary |
|---|---|---|
| DAK | Mora, project/timeline contracts, local file selection, UI and permission boundary | Does not own audio DSP or claim a kernel compositor |
| VentuSample | Audio playback, sample generation, multitrack CrateGraph, mixing/DSP and offline audio print | Sole owner of audio implementation |
| DIND | AI video/storyboard, shot/chunk/continuity, VFX/compositing and NLE delivery plans | Actual inference/render requires an explicitly configured host adapter |
| Reaper | Scripts, deterministic workflow and automation policy | Does not decode/encode media or process audio buffers |
| Pytyliki | Bounded CPU/processor profiling | Evidence only; no hardware write |
| OPlague | Read-only device/driver/GPU evidence | No driver installation or privileged hardware changes from the app |
| Kaskad | Exact arithmetic and provenance-backed mathematical evidence | Does not replace runtime tests |
| SAM | CI/review/merge policy | Required checks and branch protection remain authoritative |
| Potreby | Optional user-selected sprite atlases/art assets | Not a runtime dependency of the editor |

The existing DAK federation contains the eight pinned upstream source portfolios. A vendored source tree is provenance and availability, not proof that its host adapter is active. Kungen is excluded from this media integration.

## Current implementation

### Browser-local features

The app can import selected local video/audio/image files, retain browser object URLs during the session, display images, and use the browser's native audio/video decoder for preview. It builds a non-destructive timeline model with separate video/audio/overlay tracks and supports clip insertion, selection, split, delete, markers, transform metadata, playhead seek, bounded undo/redo, profile changes, local project metadata save/open, and an export-plan JSON.

No source file is rewritten. No media is uploaded. Local project persistence stores the edit graph and asset metadata, not the binary media. On project reopen, the user must select the original sources again.

### Export boundary

The export plan validates the selected container/codec pair, dimensions, rational frame rate and bitrate. It deliberately returns `host_adapter_required`. It does not create MP4/MOV/WebM/MKV files, synthesize audio, mux streams, or claim a rendered master. A real export adapter must probe FFmpeg/ffprobe and encoders, validate the media graph, request an explicit destination write, run bounded jobs, verify output streams/duration/frame count/audio sync and SHA-256, then return an evidence-bearing artifact receipt.

### Audio boundary

The Media Studio panel does not contain a second DSP engine, VST host, sampler, MIDI sequencer, mixing bus, limiter, mastering chain or realtime audio callback. Those remain VentuSample responsibilities. The DAK PCM API is a system device boundary, not the user's music-production engine, and its documented baseline does not include concrete HDA/USB audio drivers.

### Photo boundary

The current slice previews user-selected browser-decodable images and stores transforms. RAW development, PSD layer editing, clone/heal, object removal, face recognition, EXIF geotag search, HDR and color-managed print workflows require dedicated image adapters. Kavun remains the existing DAK gallery/search domain; this panel is not a replacement for its native photo library.

## Versioned contracts

- `include/dak/media_studio.h` and `native/media_studio/`: host-testable C11 ABI with fixed-capacity project records, fail-closed validation, rational frame/time conversion, clip splitting and export-profile checking. This is an application contract library, not a kernel decoder or encoder.
- `mora/media-studio-core.js`: frame/time conversion, project and clip model, validation and export plan.
- `mora/media-studio.js`: panel UI and local-file workflow.
- `mora/media-studio.css`: responsive Mora styling.
- `schemas/media-project.v1.schema.json`: project schema.
- `catalogs/media-capabilities.v1.json`: capability states, including unavailable/host-gated features.
- `federation/media-studio-ecosystem.v1.json`: peer ownership and handoff map.

## Verification

Run the focused contract tests:

```sh
node --test tests/media-studio.test.mjs
node --check mora/media-studio.js
node --check mora/media-studio-core.js
```

Run the full DAK JavaScript suite:

```sh
npm test
```

The new panel is a Mora browser/workspace surface. It is not evidence of a booted native DAK compositor session, kernel media service, hardware-qualified audio driver, full-feature NLE, native RAW editor or finished video encoder.
