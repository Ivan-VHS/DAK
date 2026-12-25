# Duck OS · Mora ImageForge integration v1

## Purpose

Expose the Reaper ImageForge runtime as a first-party creative tool in Mora. Duck owns the OS-side service boundary, user permissions, filesystem picker, GPU policy and application lifecycle. Reaper owns inference and model/pipeline semantics.

## Runtime boundary

Duck's user-local stores are configured by the service manifest:

- Models: `~/.local/share/duck/models/image/`
- Generated images and metadata: `~/.local/share/duck/images/`

The host service runner must expand the user-home path and grant access only to these stores and to user-selected source images.

The initial provider is a host-side Reaper process. Install the inference extras, run the hardware preflight, and populate the same model store used by the service manifest:

~~~sh
cd /path/to/Reaper
python -m pip install -e '.[imageforge]'
reaper-imageforge doctor
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" install --preset full
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" models
~~~

The full preset installs SDXL Base 1.0 and Animagine XL 4.0 as local FP16 Diffusers/Safetensors models. On CUDA/ROCm the practical minimum is 8 GiB dedicated VRAM plus 24 GiB RAM; on Apple MPS, 32 GiB unified memory is recommended. Keep at least 18 GiB free in the model store. For a CUDA card with less than 12 GiB VRAM, launch with the global --low-vram flag to enable CPU offload. These values are conservative recommendations, not guarantees. The Reaper installer stops before downloading if the workstation fails the accelerator/RAM/disk preflight.

Then start the user service:

~~~sh
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" --output-dir "$HOME/.local/share/duck/images" serve --host 127.0.0.1 --port 8765
~~~

On a lower-memory CUDA workstation, add --low-vram before the serve subcommand.

The service is intentionally bound to loopback. The DAK service manifest at services/imageforge/manifest.v1.json records the expected command, endpoints and capabilities. Its current maturity is host-adapter-contract; it must not be presented as a freestanding kernel feature until Duck's user-service host can launch and supervise it.

## Mora surface

Add ImageForge to the Creative category with a compact native window layout:

- Left rail: prompt, negative prompt, task, model, recent presets and generation queue.
- Main canvas: image preview, compare, zoom, pan and generated batch strip.
- Inspector: width/height, steps, guidance, seed, scheduler, strength, LoRA and ControlNet scale.
- Footer: GPU/device, model readiness, VRAM status, progress, elapsed time and output location.

Use Duck's black / white / yellow design tokens and shared Mora window chrome. Keep generation controls disabled until a compatible model is available.

## Supported workflows

Text-to-image, image-to-image, masked inpainting, outpainting, ControlNet conditioning and diffusion upscaling. Images are written to a user-selected output folder; model weights stay in a local model store and are not bundled into the OS image.

## Capability checks

Before submission, the Mora host adapter must verify the application has read access to the chosen source/mask/control images, read access to the selected model, and write access to the chosen output folder. Never accept arbitrary remote URLs or non-loopback API endpoints from an untrusted project manifest. Send a stable `Idempotency-Key` for each user-approved generation and reuse it only when retrying the exact same request. A repeated key with the same request returns the existing job; a different payload with the same key returns HTTP 409. A full queue returns HTTP 429 and should be shown as a retryable state.

## Required UI states

Model store empty, scanning, model ready, model incompatible with task, GPU unavailable, CPU fallback, queue waiting, generating, completed, cancelled, failed, permission denied and disk full. A successful API submission is not a successful image; only a completed job with an existing output file is success. The job status is top-level in `GET /v1/generations/{id}`; a completed job's image paths, model, seed and metadata are nested under `result` and must be normalized before gallery import.

## Acceptance

1. Mora discovers the app from a versioned manifest.
2. The service starts under the user-service supervisor, not as a kernel subsystem.
3. The host enforces filesystem and GPU capability checks.
4. Generation is asynchronous and cancellable at the job/provider boundary in a later API revision.
5. Output files are indexed in the user's creative library with prompt, model and seed provenance.
6. Native integration tests prove that a disconnected service or missing model is shown as unavailable, not silently simulated.
