# DAK live sprite renderer v1

**Contract:** \`dak.sprite-renderer/v1\`  
**Owner:** DAK Game Runtime  
**Language:** C17  
**Scope:** host/user-space rendering library and software reference backend

## Purpose

The Game Engine Core previously produced bounded render snapshots but did not turn them into pixels. This module fills that gap with an allocation-free, frame-driven sprite renderer. It is shared engine infrastructure: games provide their own atlas pages, frame records, animation clips and instances.

The module is deliberately a host/user-space library. It does not run in the Stage 1 kernel, claim a GPU driver, create a swapchain or present to a display. A future Vulkan/other GPU provider can consume the same sorted instances and resource IDs without changing simulation policy.

## Data model and live updates

A sprite asset is an integer \`asset_id\` that resolves to a clip. A still image is represented by a one-frame clip. A clip is a range in a flat frame table; each frame identifies an atlas page, its generation, source rectangle, duration and pivot. The total clip duration is validated against the sum of frame durations.

Animation time is derived from \`now_us - start_time_us\`, not a per-frame counter. Loop, one-shot and ping-pong playback, variable frame duration and a Q16.16 playback rate are resolved at render time. This avoids accumulated frame drift and makes presentation independent of the simulation tick rate.

Atlas pages are registered, replaced with a strictly newer generation, and unloaded at frame boundaries. Frames reference both page ID and generation. An old frame can never silently sample newly uploaded texture memory: a generation mismatch is skipped and counted until matching metadata is published.

All page, frame, clip, instance and sort storage is caller-owned. The renderer performs no heap allocation and takes no locks. The host serializes page updates and rendering, and supplies two index buffers for stable radix sorting.

## Pixel accuracy and artifact prevention

- Source and destination use premultiplied ARGB8888. Source RGB channels are expected to be multiplied by alpha.
- Tinting preserves premultiplication; source-over blending is performed in premultiplied space. Transparent texels therefore cannot inject hidden RGB into edge pixels.
- Pixel-art scaling uses nearest-neighbour sampling and snaps the scaled pivot to integer destination pixels. No bilinear sampling, mipmapping or cross-frame atlas filtering is enabled in this reference backend.
- Sampling is constrained to the selected frame rectangle. Atlas padding/extrusion remains recommended for any future filtered GPU backend.
- Layer and Y ordering uses a stable radix sort. Equal keys retain submission order; transparent sprites are not arbitrarily reordered by texture page.
- Target and page bounds, strides, buffer sizes, generations and instance scales are validated before drawing.

The reference backend is intentionally crisp rather than soft. If a title needs filtered artwork, it should use a separate premultiplied-alpha GPU path with extruded atlas borders and matching blend state, rather than silently changing the pixel-art path.

## Runtime integration

1. Load/prepare atlas pages and frame/clip tables outside the frame loop.
2. Initialize the renderer with caller-owned page descriptors and sort buffers.
3. Register atlas pages when they become resident; unload them when no longer needed.
4. Convert each engine render snapshot or game-specific render state into \`DakSpriteInstance\` records.
5. Call \`dak_sprite_renderer_render\` once per presentation frame with the monotonic presentation clock.
6. Inspect \`DakSpriteRenderStats\` for submitted/drawn/skipped instances, page switches and covered pixels.

The DAK Game Engine Core remains responsible for simulation and stable entity handles. The renderer remains responsible for resolving asset IDs, animation frames, painter order and pixel composition. Reaper continues to validate bounded \`sprite.set\` command intent; it does not perform graphics or gain device authority.

## Build and tests

\`\`\`sh
cmake -S . -B build -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_sprite_renderer_tests --parallel
ctest --test-dir build --output-on-failure -R dak-sprite-renderer
\`\`\`

The C test suite covers live frame selection, looping, stable painter order, transparent-pixel preservation, streamed page unload, generation mismatch and fail-before-write argument validation.

## Current boundaries

This increment provides a deterministic CPU reference renderer for 2D sprites. It does not claim GPU acceleration, Vulkan, hardware scanout, an image decoder, disk/network transport, an atlas packer, filtered resampling, skeletal animation, a production presentation scheduler or a fully integrated Potreby game build. Game projects can adopt this stable ABI and their own host adapter; production GPU integration still requires a qualified provider and device-level evidence.
