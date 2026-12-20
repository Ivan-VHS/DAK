# Moi — AI Virtual Fitting

**Integrated application:** DAK / MORA · **Compatibility path:** projects/vertical-wardrobe/ · **Maturity:** interactive manual preview plus optional local AI adapter.

Moi continues the existing Vertical Wardrobe Studio work. The existing photo canvas, ten original apparel modules, custom garment import, draggable 2D layers, 100-rule wear code, compatibility checks, session builds and PNG export are retained.

## Two fitting modes

### Manual 2D mode — always available

- Upload a photo of an adult subject you own or have permission to use.
- Add one of the ten original garment models or a user-selected clothing image.
- Move, scale, rotate, reorder and remove layers.
- Review compatibility and the 100-rule vertical wear code.
- Save session builds and export a PNG mockup.

The manual canvas remains available when AI dependencies, model weights or a compatible GPU are absent.

### Optional local AI mode

- DWPose keypoints and pose visualisation.
- 18-class body/clothing semantic segmentation preview.
- Generative virtual try-on for tops, bottoms or one-pieces, one garment category per pass.
- AI input can use a user-supplied apparel photo or the selected built-in garment as a clearly labelled SVG catalogue reference. The latter is a schematic, not a photograph of the real product or fabric.
- Optional CPU inference or CUDA inference after the user installs a matching PyTorch build.
- Runtime state distinguishes a missing provider, missing weights, ready-to-load weights and an actually loaded model. Installing files alone is not reported as loaded inference.

The AI adapter is not a physical fabric solver. It does not provide certified measurements, garment patterns, exact sizing, or guaranteed seam/logo preservation. Generated pixels are a visual estimate, not a fit guarantee. Catalogue SVG references are illustrative inputs and can produce less reliable garment details than real apparel photographs.

## Run the browser application

From the repository root:

~~~sh
python -m http.server 4173
~~~

Open http://127.0.0.1:4173/projects/vertical-wardrobe/ or launch Moi from MORA.

## Install the optional AI provider

Read ai/README.md before installing. The bundled FASHN Human Parser inherits NVIDIA SegFormer licence terms limited to permitted non-commercial research/evaluation use. Do not enable it for commercial use. Commercial DAK packaging requires a replacement parser with compatible licensing. Model weights are downloaded separately and are never committed to this repository.

Use Python 3.10–3.12 in a virtual environment. Select the correct CPU/CUDA PyTorch build first, then follow the commands in ai/README.md. The local service listens only on 127.0.0.1:8765 and requires explicit acknowledgement before it starts.

## Privacy boundary

- The browser preview does not upload photos to a cloud endpoint.
- The optional AI browser client sends images only to the loopback Moi service on this machine after three confirmations: local AI processing consent, adult subject, and photo-use rights.
- The service rejects remote hosts/origins, limits image bytes and pixel dimensions, strips EXIF metadata during decode, keeps image inputs/outputs in memory, and does not persist photos.
- Local model installation is a separate, explicit action. Inference is configured for offline model access.
- Do not expose the loopback API via LAN, proxy, tunnel or public host.

## Verification and maturity

The AI request boundary, licence gate and C11 admission contract have regression tests. Model weights are not included.

Not verified in this repository task: actual model-weight download, live CUDA/CPU inference on target hardware, output-quality acceptance and any commercially compatible parser. The current FASHN Human Parser path remains an experimental research/evaluation adapter.
