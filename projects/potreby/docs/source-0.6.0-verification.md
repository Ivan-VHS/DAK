# Potreby 0.6.0 source and artwork verification

## Verified source snapshot

The user-provided Potreby 0.6.0 source archive was checked locally before this report was written.

- Archive: `Potreby-0.6.0-source-package.tar.xz`
- SHA-256: `6c1cd977d89c0e862bf965e340909715d9ea509e6d601dda3ceff34a6175bfc0`
- Source entry point: `source/main.cpp`
- Build system: CMake, C++20, X11, libpng
- Native build result: Release build succeeded.
- CTest result: 4/4 passed, including the Xvfb asset self-test.
- `--self-test`: passed, 15 fighters and 9 arenas.
- `--asset-self-test`: passed, 4 action atlases, 15 fighter tiles per action, 60 normal masks and 60 mirrored masks.

These results describe the exact 0.6.0 source snapshot and its assets. They are not a claim that the archive has already replaced the current 0.5.0 package tracked in this Git branch.

## What is actually present in 0.6.0

- 15 standalone full-body fighter PNGs.
- Four RGBA action atlases: idle, punch, kick and guard.
- Each action atlas is 1280×1152, laid out as 5 columns × 3 rows of 256×384 fighter cells.
- All nine arenas are represented in the game, but their background scenes are still produced by a shared procedural X11 drawing routine with palette variation and a few stage-specific details.

The 15 visual timing steps at 60 Hz are runtime pose/effect interpolation over four authored action poses. They are not 15 individually hand-authored cells per move. That is recorded in `assets/artwork-release-manifest.v1.json` and checked by `tools/validate_artwork.py`.

## Render/backend work in DAK

The DAK branch adds a backend-neutral C17 packet builder, a C++20 animation bridge and an OpenGL 3.3/GLX X11 renderer. The GLX renderer consumes DAK instance/batch packets, uploads RGBA8 and INDEX8 texture-array pages, resolves palette layers, streams and evicts atlas layers, draws PMA sprites, captures screenshots and records frame-pacing percentiles.

`PotrebyX11Renderer::buildAndDrawFrame` joins the DAK packet builder to GLX submission in one host-loop call. The separate 0.6.0 `source/main.cpp` still uses its legacy Xlib Pixmap path; replacing that packaged host loop with the GLX overlay path remains an integration gate. The GLX backend and its Xvfb test must pass CI on the final PR head before they are marked verified.

## Remaining content and combat gates

- Hand-author 15-frame cels for each actual move, not only action-pose interpolation.
- Align each cel with Reaper-authored startup/active/recovery and hit/hurt-box frame data.
- Create background, far/mid parallax, foreground and lighting assets for all nine stages.
- Run fixed-seed screenshot comparison on the packaged game window.
- Run the pinned Reaper reference runtime acceptance tests and native conformance suite. The 0.6.0 native self-test alone does not prove the Reaper runtime was executed.

## Repeatable local checks

```sh
cmake -S . -B build -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_engine dak_game_render_tests potreby_x11_renderer_tests --parallel
ctest --test-dir build --output-on-failure -R 'dak-game-live-sprite-rendering|potreby-x11-glx-renderer|potreby-x11-visual-regression'

python projects/potreby/tools/validate_artwork.py /path/to/Potreby-0.6.0
python projects/potreby/tools/validate_artwork.py /path/to/Potreby-0.6.0 --strict-release
```

The artwork check is intentionally non-zero only for unreadable inputs by default; `--strict-release` fails until the full cel and arena-layer requirements are met.
