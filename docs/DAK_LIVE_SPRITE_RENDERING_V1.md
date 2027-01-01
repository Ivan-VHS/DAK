# DAK Live Sprite Rendering v1

The renderer contract is a backend-neutral, allocation-free preparation stage between deterministic animation poses and the platform GPU backend. It does not own the window, graphics context, GPU resources, decoder, or asynchronous asset streamer.

## Runtime path

1. Reaper advances deterministic gameplay on its 60 Hz simulation tick. The animation runtime resolves a `DakGameAnimationPose`.
2. `dak_game_render_expand_pose` converts the frame and each visible layered part into independent draw records. Hitboxes and hurtboxes remain separate gameplay data.
3. The asset catalog maps stable asset IDs to integer atlas rectangles and logical pages. Run `dak_game_render_catalog_validate` once when a catalog version is loaded or replaced; do not call the full catalog validator inside the frame loop. Publish an immutable catalog snapshot for each render frame, with residency changes applied between snapshots. A page maps to a texture-array set and layer.
4. `dak_game_render_build_frame` resolves residency, validates alpha/sampler compatibility, prepares UVs, performs pixel snapping when requested, sorts records and emits GPU instances plus contiguous batch ranges.
5. The platform backend uploads instance records once per frame (or through a ring/persistent-mapped buffer), binds one texture array per batch and issues one instanced quad draw per batch.

All runtime buffers are caller-owned. The hot path does not allocate or lock. On `DAK_GAME_BUFFER_TOO_SMALL`, the report supplies required capacity values; grow buffers outside the frame loop.

## Artifact-free asset rules

- Frame and page tables are sorted by strictly increasing stable IDs. Frame rectangles are integer pixel rectangles; pivots are Q16.16 pixel values.
- Pages in the same texture-array set have identical dimensions, mip count and alpha mode. A layer is unique within its set.
- Pixel-art frames force nearest filtering. Pixel-snap is applied to the world anchor, never to simulation coordinates or the camera. For stable pixel art, use integer display scales and avoid arbitrary sprite rotation; nearest sampling prevents blur but cannot make a rotated pixel grid geometrically exact.
- Linear sampling uses first/last texel-centre UVs, preventing base-level bilinear taps from crossing into adjacent atlas frames.
- Mipmapped assets require a mip-safe frame with extruded borders. The packer must generate mip levels from isolated, edge-dilated frames; the backend clamps max LOD to levels actually generated.
- Transparent atlases store premultiplied-alpha pixels. RGB must be premultiplied before filtering and mip generation. Transparent blend modes are rejected against straight-alpha or opaque page declarations.
- Missing/nonresident assets resolve to a resident fallback frame. Requested and resolved IDs plus a placeholder flag remain available for telemetry.

## Ordering and instancing

The packet builder produces opaque, regular premultiplied-translucency and additive passes. All passes preserve authored layer order before state sorting. Within an opaque/additive layer, records are grouped by texture array, blend mode and sampler. Translucent records preserve layer order, are sorted far-to-near within a layer and retain their authored order at equal depth. Texture-set IDs must not reorder equal-depth translucent sprites: doing so changes source-over composition and produces visible colour/halo artifacts. Opaque/additive records may still optimize texture state. Distinct layers of one texture array do not split a batch. Stable authored order and original input index are deterministic tie-breakers.

A backend consumes a canonical quad plus `DakGameSpriteInstance` attributes: array layer, UV rectangle, size, transform, pivot/support anchor, tint, palette, blend, sampler and flags. The camera/view-projection matrix is supplied by the platform backend. For the depth-tested path, the backend maps layer/depth to monotonic clip-space depth, enables depth test/write for opaque, then depth test without writes for premultiplied transparency.

## Potreby host frame adapter

`DakAnimationBridge::advanceAndPrepareRenderFrame` is the C++20 composition entry point for a game frame. It advances the presentation pose by the authoritative simulation tick count and time scale (zero freezes presentation during hitstop), expands the current pose into draw records, resolves atlas IDs, and produces sorted GPU instance and batch arrays. The adapter accepts only caller-owned buffers.

If a buffer is too small, the advance call still returns the current pose and reports `DAK_GAME_BUFFER_TOO_SMALL`. The host should allocate/resize outside the frame loop and call `prepareRenderFrame` again with that returned pose. It must not submit the same simulation ticks a second time.

`validateRenderCatalog` remains a load/refresh boundary; it should not run per frame.

## Boundaries and qualification

This is the CPU packet-builder/API contract, not yet a complete platform renderer. A real backend still must create the context, upload atlas pages and instance buffers, compile shaders, configure blend/sampler state, issue instanced draws, handle device loss and record GPU timings. Potreby's X11 presentation adapter must call this API for end-to-end live rendering.

The new C tests cover composite pose expansion, texture-array batching, layer-order preservation across texture sets, a 4,096-sprite single-batch workload, pixel-art filtering, premultiplied alpha validation, transparent sort order, UV edge isolation, fallback streaming and capacity reporting. Before merge, qualify with the repository's ASan/UBSan workflow and a backend screenshot suite containing nearest/linear/mip sampling, alpha fringes, flips, rotations, large batches and streaming misses. Record p50/p95/p99 CPU packet-build time, GPU draw time, batch/instance counts and frame pacing on the target GPU tiers; do not claim performance targets until measured.
