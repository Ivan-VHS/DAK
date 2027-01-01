# DAK Live Sprite Rendering v1

The renderer contract is a backend-neutral, allocation-free preparation stage between deterministic animation poses and the platform GPU backend. It does not own the window, graphics context, GPU resources, decoder, or asynchronous asset streamer.

## Runtime path

1. Reaper advances deterministic gameplay on its 60 Hz simulation tick. The animation runtime resolves a `DakGameAnimationPose`.
2. `dak_game_render_expand_pose` converts the frame and each visible layered part into independent draw records. Hitboxes and hurtboxes remain separate gameplay data.
3. The asset catalog maps stable asset IDs to integer atlas rectangles and logical pages. Run `dak_game_render_catalog_validate` once when a catalog version is loaded or replaced; do not call the full catalog validator inside the frame loop. Publish an immutable catalog snapshot for each render frame, with residency changes applied between snapshots. A page maps to a texture-array set and layer.
4. `dak_game_render_build_frame` resolves residency, validates alpha/sampler compatibility, prepares UVs, performs pixel snapping when requested, sorts records and emits GPU instances plus contiguous batch ranges.
5. The platform backend uploads instance records once per frame (or through a ring/persistent-mapped buffer), binds one texture array per batch and issues one instanced quad draw per batch.

All runtime buffers are caller-owned. The hot path does not allocate or lock. On `DAK_GAME_BUFFER_TOO_SMALL`, the report supplies required capacity values; grow buffers outside the frame loop.

## Time-based animation timeline

The existing immutable `DakGameAnimationClip` data is flattened once into a GPU-uploadable timeline catalog:

- A clip table stores stable clip IDs, loop mode, total duration, frame/part ranges and cycle duration.
- A frame table stores asset IDs, durations, palette IDs, support anchors, visual offsets, layer and animation phase.
- A part table stores composite image components contiguously.
- A timeline-entry table stores cumulative start ticks and global frame indices. Loop clips use the forward sequence; ping-pong clips use `0..n-1,n-2..1`, without repeating the endpoints.

Each visible actor/track supplies only a clip index, a Q16.16 monotonic simulation-time start, a local-time offset, direction (+1 forward / -1 reverse), playback rate and world-time scale. The selected entry is a pure function of those values and the immutable timeline tables. The CPU resolver uses binary search and is the reference/fallback implementation; a capable graphics backend can evaluate the same table lookup from instance data in a vertex/compute shader. The table is not a claim that a GPU shader has already been integrated.

To pause a track without resetting it, rebase the track at the current absolute simulation time and preserve its accumulated `local_time_offset_q16`, then set world-time scale to zero. When resuming or changing speed, rebase again with the resolved local time and the new scale. All tracks use the same monotonic Q16.16 time domain; gameplay remains on fixed authoritative simulation ticks.

Once clips clamp on the final frame when moving forward or the first frame in reverse and expose a completed flag. Loop clips wrap in either direction by their full cycle duration. Ping-pong clips reverse at the endpoints without displaying endpoint frames twice; the track direction can also traverse the same cycle backwards. This allows thousands of objects to share one immutable clip while each receives a different start time or phase offset.

The timeline is presentation data only. CPU simulation continues to own hitbox/hurtbox state, collision, damage, animation events that affect gameplay, root-motion acceptance and deterministic replay. The GPU may choose which raster frame is visible; it must never decide when a hit connects or when a gameplay event fires.

## Artifact-free asset rules

- Frame and page tables are sorted by strictly increasing stable IDs. Frame rectangles are integer pixel rectangles; pivots are Q16.16 pixel values.
- Pages in the same texture-array set have identical dimensions, mip count, alpha mode and pixel format. A layer is unique within its set. Supported page formats are RGBA8 and INDEX8; the page alpha mode describes the final sampled colour, including palette output for indexed pages.
- INDEX8 pages always use nearest index sampling. The shader reads the integer palette index first and resolves it through the frame/sprite palette ID afterward; never bilinearly interpolate palette indices as if they were colours. Palette entries used by translucent pages must already be premultiplied.
- Pixel-art frames and INDEX8 pages force nearest filtering. Pixel-snap is applied to the world anchor, never to simulation coordinates or the camera. For stable pixel art, use integer display scales and avoid arbitrary sprite rotation; nearest sampling prevents blur but cannot make a rotated pixel grid geometrically exact.
- Linear sampling uses first/last texel-centre UVs, preventing base-level bilinear taps from crossing into adjacent atlas frames.
- Mipmapped assets require a mip-safe frame with extruded borders. The packer must generate mip levels from isolated, edge-dilated frames; the backend clamps max LOD to levels actually generated.
- Transparent atlases store premultiplied-alpha pixels. RGB must be premultiplied before filtering and mip generation. Transparent blend modes are rejected against straight-alpha or opaque page declarations.
- Missing/nonresident assets resolve to a resident fallback frame. Requested and resolved IDs plus a placeholder flag remain available for telemetry.

## Ordering and instancing

The packet builder produces opaque, regular premultiplied-translucency and additive passes. All passes preserve authored layer order before state sorting. Within an opaque/additive layer, records are grouped by texture array, blend mode and sampler. Translucent records preserve layer order, are sorted far-to-near within a layer and retain their authored order at equal depth. Texture-set IDs must not reorder equal-depth translucent sprites: doing so changes source-over composition and produces visible colour/halo artifacts. Opaque/additive records may still optimize texture state. Distinct layers of one texture array do not split a batch. Stable authored order and original input index are deterministic tie-breakers.

A backend consumes a canonical quad plus `DakGameSpriteInstance` attributes: array layer, UV rectangle, size, transform, pivot/support anchor, tint, palette, blend, sampler and flags. For INDEX8 sets, the backend binds the matching integer/index texture format and the palette table selected by `palette_id`; it must fetch the index discretely before colour lookup. The camera/view-projection matrix is supplied by the platform backend. For the depth-tested path, the backend maps layer/depth to monotonic clip-space depth, enables depth test/write for opaque, then depth test without writes for premultiplied transparency.

## Potreby host frame adapter

`DakAnimationBridge::advanceAndPrepareRenderFrame` is the C++20 composition entry point for a game frame. It advances the presentation pose by the authoritative simulation tick count and time scale (zero freezes presentation during hitstop), expands the current pose into draw records, resolves atlas IDs, and produces sorted GPU instance and batch arrays. The adapter accepts only caller-owned buffers.

If a buffer is too small, the advance call still returns the current pose and reports `DAK_GAME_BUFFER_TOO_SMALL`. The host should allocate/resize outside the frame loop and call `prepareRenderFrame` again with that returned pose. It must not submit the same simulation ticks a second time.

`validateRenderCatalog` remains a load/refresh boundary; it should not run per frame.

## Boundaries and qualification

This is the CPU packet-builder/API contract, not yet a complete platform renderer. A real backend still must create the context, upload atlas pages and instance buffers, compile shaders, configure blend/sampler state, issue instanced draws, handle device loss and record GPU timings. Potreby's X11 presentation adapter must call this API for end-to-end live rendering.

The new C tests cover time-based once/loop/ping-pong and reverse timeline building/resolution, paused/rebased tracks, composite timeline-frame expansion, atlas catalog validation, texture-array batching, indexed-palette filtering, layer-order preservation across texture sets, a 4,096-sprite single-batch workload, pixel-art filtering, premultiplied alpha validation, transparent sort order, UV edge isolation, fallback streaming and capacity reporting. Before merge, qualify with the repository's ASan/UBSan workflow and a backend screenshot suite containing nearest/linear/mip sampling, alpha fringes, flips, rotations, large batches and streaming misses. Record p50/p95/p99 CPU packet-build time, GPU draw time, batch/instance counts and frame pacing on the target GPU tiers; do not claim performance targets until measured.

## OpenGL 3.3/GLX X11 backend

The DAK repository contains `projects/potreby/integration/potreby_x11_renderer.*`, a concrete Linux X11/GLX backend:

- creates a GLX OpenGL 3.3 core context and X11 window;
- compiles GLSL 330 shaders for RGBA8 and integer INDEX8 atlas sampling plus palette-array lookup;
- uploads immutable texture-array layouts, premultiplied RGBA layers and integer index layers;
- streams or evicts an individual preallocated layer without reallocating the whole array;
- validates residency, texture layer, sampler, palette and contiguous render batch ranges before issuing draws;
- consumes the canonical `DakGameSpriteInstance`/`DakGameRenderBatch` packet and reports p50/p95/p99 frame times;
- captures a front-buffer PPM image for fixed-pixel assertions.

`PotrebyX11Renderer::buildAndDrawFrame` calls the DAK packet builder and immediately submits the resulting batches. The CTest Xvfb integration covers atlas upload, indexed palette sampling, PMA composition, a clean stage corner, stream/evict, fallback resolution, screenshot capture and frame pacing. This proves the renderer component and its packet path; it does not yet replace the legacy Xlib Pixmap render loop inside the packaged Potreby 0.6.0 `source/main.cpp`.

