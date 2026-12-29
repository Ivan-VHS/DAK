# DIND Reaper Prompt-to-Video 4.1.0

This source package extends the existing DIND application with the advanced Reaper-native video-generation planner under `src/ai_video_v4/`. All application and pipeline logic in the package is `.rpr`.

## Prompt-first workflow

1. `build_prompt_to_storyboard_action()` converts a free-form prompt, visual direction, duration, and reference assets into a versioned storyboard-planning request for an explicitly approved director host.
2. The trusted host returns `dind.ai_storyboard_result.v1`, including a source digest, planner model/revision provenance, and shot list.
3. `validate_storyboard_result()` checks the returned shots against project and timeline contracts.
4. `prepare_video_from_storyboard_result()` compiles the validated storyboard into shot/chunk generation plans, provider submission envelopes, continuity hand-offs, VFX/compositing requests, quality gates, and timeline clips.
5. The host validates a real provider workflow, uploads inputs, submits the job, polls progress, retrieves outputs, and returns evidence. DIND does not mark a plan as rendered without that evidence.

## Included Reaper modules

`src/ai_video_v4/` contains contracts, styles, prompt compiler, storyboard/timeline, frame/keyframe and easing plans, long-shot chunking, temporal continuity, provider/ComfyUI contracts, generic asynchronous HTTP provider contract, generation orchestration, anatomy review, anime keying, optics, VFX/AOV compositing, quality gates, NLE/delivery plans, manifest, and compatibility entry points.

Examples are under `examples/ai_video_v4/`; the acceptance suite is `tests/test_dind_ai_video_v4.rpr`.

## Providers

- `comfyui.local.server.v1`: local ComfyUI HTTP/WebSocket contract. Requires an API-format workflow graph exported from ComfyUI.
- `comfy.api.v2`: hosted or proxy-backed Comfy API v2 contract.
- `generic.async.http.v1`: provider-neutral asynchronous HTTP contract with explicit versioned request/response mappings.

The host adapter owns endpoint configuration and credentials. Secrets must stay in an OS-backed secret store; `.rpr` files contain only stable provider IDs and non-secret mapping metadata.

## Capability boundary

This is a Reaper orchestration and contract layer, not a bundled model or inference server. It includes no model weights, API credentials, ComfyUI workflow graph tied to a specific installed model, GPU runtime, network client, video decoder, compositor binary, or encoder binary. The Reaper reference runtime does not perform implicit network, GPU, filesystem, or media-rendering side effects.

Actual generation requires a trusted DIND Host adapter with explicit user-approved capabilities for storyboard planning, input upload, provider submission, polling, output retrieval/cancellation, media probing, timeline assembly, and encoding. A `PLAN_READY` or `HOST_ACTION_REQUIRED` result is not a generated video. The host must return a provenance-bearing result manifest and pass media/quality validation before DIND imports it as completed media.

Audio remains in the existing DIND audio plan / VentuSample integration path; this add-on does not duplicate audio DSP.

## Runtime verification

The package was checked statically for import resolution, balanced delimiters, and absence of legacy `fn`/`let`/`return` syntax in executable code. The Reaper runtime is not installed in the packaging environment, so the acceptance suite has not been executed and no compiler/runtime pass is claimed.