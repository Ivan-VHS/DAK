# Vertical Wardrobe Studio

**Integrated application:** DAK / MORA · **Path:** `projects/vertical-wardrobe/` · **Maturity:** interactive browser preview.

A local-first virtual fitting room and rule-based wardrobe assembly workspace. The core idea is a sportswear dress code: garment order, silhouette, graphic hierarchy, fit and functional compatibility — not a list of pre-made outfits.

## Features
- Photo canvas for a user-selected adult subject.
- JPEG/PNG/WebP import with size and dimension checks.
- Ten original apparel modules, including a micro-flamingo overshirt and double-rail cargo trousers.
- Custom garment image import; transparent PNG/WebP is recommended.
- Draggable overlays with scale, rotation, z-order and removal.
- 100 wear rules in ten normative areas.
- Live compatibility review, session-local saved builds and local PNG export.
- MORA sidebar and application-catalogue entry.

## Run
From the repository root:
```sh
python -m http.server 4173
```
Open `http://127.0.0.1:4173/desktop/` and select «Примерочная», or open `http://127.0.0.1:4173/projects/vertical-wardrobe/`.

## Privacy and limits
Photos remain in the current tab; no upload, network transfer or persistent photo storage. Base photos are limited to 20 MiB and 480×600–8192px; garment assets are limited to 12 MiB. Use adult subjects and only photos you own or have permission to use.

This is a **manual 2D fitting prototype**. Pose estimation, body segmentation, automatic background removal, cloth warping/physics and photorealistic try-on are not implemented. Built-in vector garments are styling mockups, not factory-ready patterns. Saved builds are session-only; PNG export is the durable artifact.
