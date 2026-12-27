# Potreby · AI fighter-art pipeline v1

Potreby consumes the Reaper ImageForge runtime as a local creative-tool provider. The game remains the owner of fighter identities, canonical roster IDs, sprite manifests, animation contracts, combat data and final asset acceptance.

## Generate a fighter concept

Start the Reaper service on the same workstation:

~~~sh
reaper-imageforge serve --host 127.0.0.1 --port 8765
~~~

Then request artwork from the Potreby repository:

~~~sh
python tools/generate_fighter_art.py --fighter VAYN --model cinematic-xl --prompt "..." --width 1024 --height 1024 --images 3
~~~

Or expose an opt-in CMake target (the ordinary game build never depends on the AI service):

~~~sh
cmake -S . -B build \
  -DPOTREBY_IMAGEFORGE_MODEL=cinematic-xl \
  -DPOTREBY_IMAGEFORGE_FIGHTER=VAYN \
  -DPOTREBY_IMAGEFORGE_PROMPT="Canonical VAYN full-body character concept, neutral pose" \
  -DPOTREBY_IMAGEFORGE_IMAGES=3
cmake --build build --target potreby-generate-fighter-art
~~~

Generated concepts are copied into build/generated/fighters/<fighter-id> by default. Source assets and release atlases are not overwritten.

## Integration contract

- Fighter ID must remain bound to the existing stable roster slot.
- Prompt, negative prompt, model ID, seed, task and source references are retained in a JSON sidecar.
- Text-to-image is used for new concepts; image-to-image and inpainting are used for controlled edits; ControlNet may condition pose or composition; upscaling is a separate explicit operation.
- An image is a candidate asset only. It does not become a production sprite frame or atlas cell automatically.
- The game's existing validation remains authoritative for alpha, pivots, silhouettes, anatomy, frame timing, left/right attack distinction, sprite bounds and deterministic runtime behavior.
- Generated art is never silently substituted for the checked-in fighter atlas.

## Optional CMake target

Configure with POTREBY_IMAGEFORGE_MODEL, POTREBY_IMAGEFORGE_FIGHTER and POTREBY_IMAGEFORGE_PROMPT to expose the target potreby-generate-fighter-art. See cmake/ImageForge.cmake.

## Hardware and model requirements

The script does not bundle AI weights or require a network API. Reaper ImageForge must be installed with the imageforge optional dependencies and a compatible local model. It sends an `Idempotency-Key` per fighter-art request; supply `--idempotency-key` when a retry must reuse a previously submitted request. A GPU is recommended for large diffusion models; CPU fallback is supported but can be very slow.
