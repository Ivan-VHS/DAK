# DAK MORA Spatial Studio v1

**Owner:** Ivan-VHS/DAK  
**Surface:** MORA browser desktop preview  
**Location:** `desktop/mora-spatial/`  
**Status:** Interactive host-side visual research module; not a native compositor feature.

## Intent

MORA Spatial Studio turns the ten form-factor directions from the v4.0 concept sheet into a navigable design collection. Each concept has its own scene, material/interaction description and local profile-selection flow. The module is separate from the existing MORA home screen so experimental spatial work does not destabilize everyday desktop navigation.

## Ten form-factor profiles

| ID | Direction | Core visual idea |
|---|---|---|
| `fluid-glass` | Fluid Glass / AMOLED membrane | Layered transparent panels, optical depth and edge highlights |
| `holo-swarm` | Spatial Holo-Swarm | A central focus surrounded by linked contextual modules |
| `bio-hybrid` | Bio-Hybrid OS / Flora-Build | Organic contours, botanical textures and calm green structure |
| `origami-fold` | Kinetic Origami Fold-Out | Folded planes that compose a wider workspace |
| `retinal-hud` | Retinal Neural Overlay / HUD-Build | Peripheral information layers around a clear focus area |
| `nanocube-cluster` | Nanocube Cluster OS | Cubic functional nodes connected as a scalable cluster |
| `quantum-crystal` | Quantum Crystal Lattice | A faceted central prism with layered translucent planes |
| `ferro-morph` | Liquid Ferro-Morph OS | Flowing metallic forms around a control surface |
| `cyber-textile` | Cyber-Textile Wearable OS | Flexible fabric surface with embroidered signal paths |
| `micro-fluid` | Micro-Fluid Desktop / Droplet Grid | Small droplet-like tools arranged as a connected grid |

## Interaction contract

- Search filters title, translated label, category, material and description.
- Selecting a card updates the scene and its explanatory feature list.
- The surprise action chooses a different profile.
- Apply stores the selected profile under `dak.mora.spatial-profile.v1` in the current browser only.
- Reset clears that local setting and returns to `fluid-glass`.
- Storage errors are contained; browsing remains available when local storage is blocked.
- All resources are local; scene renderers use bundled inline SVG, not remote images or network requests.

## Architecture boundaries and non-goals

This increment is a browser-side visual research surface. It does **not** implement retinal projection, AR glasses, holographic displays, nanocube hardware, quantum computing, physical ferrofluid controls, smart textiles, new device drivers, a compositor, a window manager or privileged kernel services. SVG motion is illustrative only. Applying a profile persists a browser-local preview choice; it does not apply a machine-wide DAK setting or configure a native rendering pipeline.

The existing Qt 6 host desktop and the DAK kernel remain separate. A future native implementation must define a versioned profile contract, device capability discovery, surface ownership, display topology, safe fallbacks and hardware qualification before any of these concepts can be described as native capabilities.

## Run

From the repository root:

```sh
python -m http.server 4173 --directory desktop
```

Open `http://127.0.0.1:4173/mora-spatial/`.

## Verification

```sh
node --check desktop/mora-spatial/app.js
node --test tests/mora-spatial-lab.test.mjs
```

The focused test covers the ten profile IDs and their renderers, local-only assets, accessible controls, reduced-motion support and versioned browser-local persistence. It does not qualify a native compositor or any physical device.
