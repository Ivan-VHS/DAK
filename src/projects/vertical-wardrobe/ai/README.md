# Moi AI — optional local inference backend

**Status:** optional experimental research/evaluation adapter. The manual 2D fitting canvas, garment catalogue, 100 wear rules, saved session builds and PNG export remain usable without this service.

## What the adapter provides

- DWPose body keypoints and pose visualisation.
- FASHN Human Parser segmentation preview (18 semantic classes: background, face, hair, clothing regions, arms, hands, legs, feet, torso and accessories).
- FASHN VTON 1.5 image generation for one garment per pass: tops, bottoms or one-pieces.
- Flat-lay or model-photo garment input. Moi also accepts a selected built-in catalogue design as a labelled SVG schematic reference; it is not a photograph of the garment or fabric.
- Local CPU or CUDA execution. The model is not bundled with DAK; weights are fetched explicitly to the user's local cache.
- Health responses distinguish `license_blocked`, `runtime_missing`, `weights_missing`, `ready_to_load` and `loaded`; `ready` becomes true only after the model has actually loaded.

This is an image-generation estimate of clothing appearance, not a physical cloth solver. It does not produce verified garment patterns, exact sizing, reliable body measurements or physics-grade fabric simulation. Results may change body details, seams, logos or garment shape. The model supports one garment category per pass; chaining results can compound generative artefacts.

## Licensing — read before installation

The FASHN VTON 1.5 inference repository declares Apache-2.0. However, its pipeline also imports **FASHN Human Parser**, whose repository states that the underlying SegFormer-derived model inherits the NVIDIA Source Code License. That license restricts the covered Work to non-commercial research/evaluation use. The Moi adapter therefore refuses inference unless the operator explicitly acknowledges this boundary with --allow-research-evaluation.

- FASHN VTON 1.5: https://github.com/fashn-AI/fashn-vton-1.5 (Apache-2.0)
- FASHN Human Parser and its licence notice: https://github.com/fashn-AI/fashn-human-parser
- NVIDIA SegFormer licence: https://github.com/NVlabs/SegFormer/blob/master/LICENSE

The opt-in is not a substitute for legal review and does not grant additional rights. **Do not enable this bundled parser for commercial use.** A commercial DAK release needs a separately licensed parser/segmentation provider or a replacement model with compatible terms and tests. No weights are redistributed in this repository.

## Install the optional provider

Use Python 3.10–3.12 in an isolated virtual environment. Install the PyTorch build for your own CPU/CUDA platform using the official PyTorch selector first: https://pytorch.org/get-started/locally/ .

From projects/vertical-wardrobe/:

~~~bash
python -m venv .venv
# Activate the environment using your platform's normal command.
python -m pip install --upgrade pip
python -m pip install -r ai/requirements-cuda.txt
python -m pip install --no-deps "git+https://github.com/fashn-AI/fashn-vton-1.5.git@194a30deb69ebf9acc445a13a8695a0d85aa16ea"
~~~

For CPU-only environments, install the CPU-specific torch/torchvision wheels first and use ai/requirements-cpu.txt instead. CPU inference can be substantially slower; it is intended for experimentation, not a responsive workstation workflow.

The model weights are around 2 GB, and the human-parser cache is about 244 MB. Download them only after reviewing the licence above:

~~~bash
python -m ai.download_models --allow-research-evaluation
~~~

The download is explicit; no model weights are fetched during normal image processing. The default cache is under ~/.cache/dak/moi/ (or the platform's home cache directory). You may override HF_HOME and MOI_WEIGHTS_DIR before running the commands.

## Start the loopback service

~~~bash
python -m ai.server --host 127.0.0.1 --port 8765 --allow-research-evaluation --allow-cpu
~~~

The start scripts ai/start-local.sh and ai/start-local.ps1 also require an explicit YES before starting. Open the existing Moi fitting application from DAK/Mora, choose **Moi AI**, then check the local runtime status.

The service:
- binds only to 127.0.0.1;
- accepts browser origins only from the exact configured local DAK/Mora origins (http://127.0.0.1:4173 and http://localhost:4173 by default);
- accepts only bounded JPEG, PNG and WebP inputs (20 MiB person, 12 MiB garment, 8192 px per side and 32 megapixels);
- requires explicit local-processing consent, confirmation of an adult subject and confirmation of photo-use rights on every request;
- runs inference in memory and does not persist input or output photographs;
- sets Hugging Face offline mode for inference after model installation.

For another local port, pass an explicit --origin http://127.0.0.1:PORT. Do not expose the service through a LAN address, reverse proxy, tunnel or public host.

## API and tests

- GET /v1/health — package, model-weight, parser-cache, licence-gate and actual load-state contract (`ready` means loaded; `can_infer` means all prerequisites are present).
- POST `/v1/try-on` accepts `garment_source=photograph` or `catalog_svg_reference`; the latter explicitly marks a vector-derived catalogue illustration.
- POST /v1/analyze — pose and segmentation previews.
- POST /v1/try-on — one-item image-generation try-on result.

The API accepts JSON/base64 images only from the configured local origin. Contract tests without model weights:

~~~bash
python -m unittest discover -s ai/tests -v
~~~

The C11 metadata/request-admission contract is tested separately in native/.

## Maturity and open gates

Implemented: loopback request validation, local-image boundaries, consent and licence gates, provider adapter, pose/segmentation preview path, try-on call path and tests for request validation.

Not verified here: real model-weight download, actual CUDA/CPU inference, generated image quality, GPU memory/performance on the user's hardware, and any commercial licence path. Model weights and hardware-dependent checks are not part of the automated contract test suite.
