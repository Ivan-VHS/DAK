# DIND AI Production Studio 5.0

Reaper-native production control plane for AI anime, animation, cartoons and films.

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/DIND@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Project Atlas

[Open the interactive project map](PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Source layout

- `dind_studio.rpr` — stable public entry point.
- `src/dind_studio.rpr` — production orchestration and typed work-order plans.
- `tests/test_dind_studio.rpr` — acceptance fixture for the complete production plan.

## Production pipeline

1. Director profile and dramatic intent.
2. Scene coverage, shot direction and storyboard panels.
3. Revision-locked character bible, model sheets, turnaround and expressions.
4. Approved pose-to-pose keyframe generation (genga).
5. Root, body, facial and camera motion controls.
6. Pose-conditioned inbetween animation (douga), chunked video generation and frame handoff.
7. Identity, anatomy, palette, camera-axis and temporal consistency gates with bounded two-pass repair and mandatory re-QC.
8. Layered VFX/CGI, AOVs and compositing plans.
9. Motivated lighting, color script, grade and display transform.
10. Dialogue/ADR, Foley, ambience, score, stem mix, picture encode, mux and master QC.

## Reaper API

Import the root module and call:

```rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
```

The request object contains:

- `project`: project id/title, kind, style, fps, dimensions and color space.
- `scenes`: ordered scene records with slugline/story beat, location/time and sound prompts.
- `shots`: shot ids, scene references, framing, staging, blocking, camera direction, keyframes, motion, VFX and lighting.
- `characters`: canonical designs with revision, face/body/silhouette/costume/palette, signature features, references and invariants.
- `director`, `grade`, `audio`, `provider`, `workflow`, `delivery`: explicit production profiles.

See `tests/test_dind_studio.rpr` for an executable example fixture.

## Execution contract

The Reaper module creates deterministic `dind.job.v1` work orders. It does not claim that a plan is a rendered film.

A separately installed and permissioned **DIND Host Adapter** must:
- validate provider workflow graphs and required model capabilities;
- require approval for generation, motion, VFX, grade, sound and encode actions;
- submit, poll, cancel and resume provider jobs with idempotency keys;
- resolve dependent video chunks by passing the preceding chunk's final frame;
- retrieve media and QC evidence, verify checksums and persist artifact manifests;
- run media processing, compositing, audio DSP, encoding and muxing.

A job stays host-required until the adapter returns an artifact and evidence. Failed or incomplete jobs must not be represented as completed masters.

## Runtime

With the Reaper runtime installed:

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
```

The compiler/runtime must be present to execute the acceptance test. Structural inspection alone is not a substitute for compiler validation or a real provider render.

## Advanced prompt-to-video engine

The advanced Reaper-native prompt-to-video extension is available at
`src/ai_video_v4/dind_main.rpr` (engine 4.1.0), with compatibility entry
points exposed from `src/dind_main.rpr`.

The prompt-first path turns a free-form prompt into an approved storyboard
request, validates model-produced shot plans, then builds provider-neutral
generation, continuity, animation, VFX/compositing, NLE and delivery plans.
Provider contracts include local ComfyUI, Comfy API v2 and generic asynchronous
HTTP adapters.

See [AI Video Engine 4.1 integration](docs/AI_VIDEO_ENGINE_4_1.md) for the
source map, examples, test entry point and execution boundaries. The engine
plans and validates jobs; actual inference, media transfer, compositing and
encoding remain responsibilities of an explicitly configured and approved
DIND Host Adapter.


## Local AI image generation

DIND uses Reaper ImageForge as its local image-generation provider for style frames, character and environment concepts, props, and approved still-image references. Start the provider from the Reaper repository with:

~~~sh
python -m pip install -e '.[imageforge]'
reaper-imageforge serve --host 127.0.0.1 --port 8765
~~~

DIND owns the creative context and review workflow; Reaper owns model loading and inference. The service does not bundle foundation-model weights. Generated stills are candidate assets, not finished animated shots. See [ImageForge integration v1](docs/IMAGEFORGE_INTEGRATION_V1.md).


Reaper-native still-image orchestration is exposed in \`src/ai_image_v1/dind_imageforge.rpr\` and from both DIND Studio APIs. Its contract fixture is \`tests/test_dind_imageforge.rpr\`:

~~~sh
python -m reaper tests/test_dind_imageforge.rpr
~~~


## Reaper-only short-anime execution path

- `src/dind_short_anime.rpr` contains the creative brief, consistent courier design, three shots, frame ranges and deterministic seeds.
- `examples/short_anime.rpr` calls the DIND API and emits its dispatch manifest; Reaper remains the only application-logic language.
- The infrastructure-only host adapter and its tests are distributed as `tools/source_bundle.part-00` through `part-04`. Install with `python tools/assemble_source_bundle.py --extract`.
- ComfyUI performs GPU inference; FFmpeg assembles and muxes the MP4; VentuSample supplies the mastered WAV. Optional Pytyliki/OPlague/Potreby data is imported only as bounded evidence or conditioning metadata; Kaskad records computational observations; DAK/Mora and SAM retain their platform/release roles.
- Start with `--dry-run`. Real rendering requires a local ComfyUI API workflow and model weights, FFmpeg/ffprobe, the VentuSample WAV and explicit `--approve`. Models and a completed MP4 are not bundled. Perceptual continuity remains a human review unless a vision-QC workflow is separately installed.

See [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md) for setup and commands.


## One-click local GPU delivery (MP4 + MP3)

`.github/workflows/render-short-anime.yml` provides a manually triggered self-hosted GPU workflow. Configure ComfyUI/Wan 2.2, FFmpeg/ffprobe with libmp3lame, the Reaper runtime, `/etc/dind/host.local.json`, and the VentuSample mastered WAV under `/var/lib/dind/projects/short-anime`. Register the runner with the `gpu` label. The workflow dry-runs by default; set `approve_generation` to true to generate the H.264/AAC MP4 and a 320 kbit/s MP3 sidecar. Both are uploaded as a GitHub Actions artifact. See [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md).


A Windows self-hosted GPU runner is supported by `.github/workflows/render-short-anime-windows.yml` (ComfyUI + FFmpeg + VentuSample WAV). See the setup guide for Windows paths and runner labels.

## Licensing and collaboration

See [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md) for the project's licensing status, distribution models, partnership options, and contribution guidance.

## Reaper delivery-integrity integration

[reaper-ops/delivery_integrity.rpr](reaper-ops/delivery_integrity.rpr) · [Integration contract](reaper-ops/README.md)

Checks timeline handoffs and host artifact receipts; audio DSP remains delegated to VentuSample.
