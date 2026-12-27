# DIND · ImageForge integration v1

## Ownership

Reaper owns local model discovery, inference, image task adapters, scheduler execution, output files and the local service API. DIND owns the creative context around each generation: project, sequence, shot, visual brief, character/environment bible, reference images, review status and downstream use.

## Generation graph

~~~text
Project / Visual Bible / Shot Brief
                |
         Prompt Composer
                |
       ImageForge Request v1
                |
   Reaper local inference service
                |
       PNG + provenance JSON
                |
     DIND asset review / tagging
                |
   Approved visual references / key art
                |
   Separate animation and video pipeline
~~~

## Reaper-native DIND entry points

The Reaper orchestration module is `src/ai_image_v1/dind_imageforge.rpr`. It validates requests, builds approval-bound `dind.job.v1` actions, composes character model-sheet and shot-keyframe prompts, and validates the returned artifact metadata. Both `src/dind_studio.rpr` and `src/ai_video_v4/dind_main.rpr` expose these image-generation operations. The executable contract fixture is `tests/test_dind_imageforge.rpr`.

The Reaper source module plans and validates a local job; only the separately permissioned host adapter can submit it to the Reaper ImageForge HTTP service. Planning is not represented as a completed inference.

## API lifecycle

1. Query GET /v1/health.
2. Query GET /v1/models and select a locally installed model that declares the requested task.
3. POST /v1/generations with the schema in contracts/imageforge-generation.v1.schema.json and a deterministic `Idempotency-Key` derived from the project, asset/shot and task identity.
4. Poll GET /v1/generations/{id} until completed or failed. The job state is top-level; for a completed job, image paths and metadata live inside the nested `result` object.
5. Normalize the job wrapper, then validate that the output path exists and the PNG can be decoded.
6. Store a DIND-side asset record with prompt, negative prompt, model ID, seed, dimensions, task, source references and approval status.

## Recommended DIND tasks

Text-to-image for initial concept art and style frames; image-to-image for continuity-preserving variations; inpainting for local design corrections; outpainting for composition extensions; ControlNet for pose/edge/depth guidance when a compatible local model is configured; upscaling for final still-image delivery.

## Consistency controls

- Keep immutable character and environment reference sets for each project.
- Store approved reference images with stable IDs and hashes.
- Never regenerate an approved reference in place.
- Preserve seed and model provenance for every variation.
- Route edited assets through review; do not mark generated output approved automatically.
- Compare identity, costume, palette, silhouette, lighting direction and composition against the canonical visual bible.

## Security and operations

The v1 provider binds to 127.0.0.1 only and loads local model files with offline-only mode. DIND must reject non-loopback API origins by default and must not send project assets to remote endpoints. Model weights are large external assets and must not be committed into the DIND repository. The Reaper service uses a single inference worker, a bounded pending queue (4 jobs by default), a 256-record history, 1 MiB JSON request bodies and HTTP 429 back-pressure when the queue is full. Clients should retry only after an existing job reaches a terminal state; they must not silently duplicate an in-flight generation.

## Maturity boundary

The Reaper ImageForge runtime and API are implemented in the Reaper repository. This document defines the DIND integration contract; a complete DIND UI, prompt composer, reference vault and shot-level approval workflow still require their own implementation and tests.
