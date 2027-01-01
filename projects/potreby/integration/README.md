# Potreby ↔ DAK animation adapter

The common implementation is owned by DAK:

- Animation C ABI: include/dak/game/animation.h
- Animation runtime: src/game_animation.c
- Sprite render ABI: include/dak/game/render.h
- Sprite packet builder: src/game_render.c
- Static target: dak_game_engine

Potreby owns fighter-specific clip/frame storage and content IDs. Reaper/Potreby combat simulation remains the authority for move state, hitboxes and its 60 Hz tick. The host creates one DakAnimationBridge per animated actor (or one per independent animation track), starts it with an immutable clip descriptor, then advances it with the number of authoritative simulation ticks and the current world-time scale.

For hitstop, pass world_time_scale_q16 = 0. Do not freeze Reaper's combat authority merely because the presentation pose is frozen. For normal speed, pass DAK_GAME_ANIMATION_Q16_ONE.

The returned pose exposes:
- a full-raster asset ID and/or composited frame parts;
- independent palette ID;
- frame phase (anticipation/startup/active/recovery/etc.);
- support anchor, draw-only offset and optional root-motion delta;
- silhouette/readability flags.

The renderer aligns support_x_q16/support_y_q16 to the actor's ground anchor. Draw offsets must not change collision position. Root motion is only applied when the authoritative movement layer accepts it.

For rendering, call `validateRenderCatalog()` once when the immutable atlas catalog is loaded or refreshed. Then call `expandRenderSprites()` for each resolved pose and pass the draw records to `dak_game_render_build_frame()` with caller-owned key/scratch/instance/batch buffers. The builder returns exact batch requirements, resolves each asset once and never allocates or locks in the frame loop. Asset residency must be published as a stable per-frame snapshot; keep the fallback page resident.

The animation clip catalog can also be flattened once with `dak_game_render_timeline_build()` into clip, frame, composite-part and timeline-entry arrays. Validate the result with `dak_game_render_timeline_catalog_validate()` before publishing it to render threads/GPU storage. A per-actor `DakGameRenderTimelineTrack` supplies a clip index, direction (+1 forward / -1 reverse), absolute Q16.16 simulation start time, playback rate, world-time scale and accumulated local-time offset. `dak_game_render_timeline_resolve()` is the deterministic CPU reference: once clips clamp, loop clips wrap in either direction and ping-pong clips reverse without duplicating endpoints. `dak_game_render_expand_timeline_frame()` converts its global frame index into ordinary sprite draw records, including composite parts.

To pause/rebase a track without resetting the animation, store the resolved `local_time_q16` into `local_time_offset_q16`, set `start_time_q16` to the current simulation timestamp, and set `world_time_scale_q16` to zero. Before resuming or changing rate, rebase at the current timestamp with the same accumulated local time and the new scale. Track time is for presentation; Reaper continues to own collision, hit confirms, phase events, root-motion acceptance and replay determinism. The GPU may choose the visible frame but cannot originate gameplay events.

The catalog distinguishes RGBA8 and indexed INDEX8 pages. INDEX8 is always sampled as a discrete index, then resolved through the frame/sprite palette ID; filtering numeric indices as colours is forbidden. Pixel-art frames use nearest sampling and optional world-anchor snap. Linear RGBA uses texel-centre UVs; mipmapped content needs explicit mip-safe edge extrusion. Transparent pages use premultiplied-alpha colour data.

This is still the backend-neutral packet/ABI layer. The packaged X11 host must consume the packets and own the GPU context, texture-array uploads, palette lookup resource, shader/depth/blend state, streaming/eviction and screenshot/performance qualification.

Use prefetch() before the anticipated frame transition. It returns asset identities only; the host asset service schedules bounded loading, cache residency, eviction and decode. Never block a simulation tick waiting for storage or a GPU upload.

This adapter and its standalone C++ link-test are integrated into the DAK repository and CI. The source package used by the current Potreby X11 prototype is still a compressed snapshot; binding the adapter into that packaged executable's render loop is explicitly not claimed complete by this integration increment.

## GLX host backend and frame entry point

The DAK X11 renderer creates an OpenGL 3.3 core GLX context, an X11 window and fixed-capacity instance storage. Its atlas upload accepts immutable page metadata plus mip payloads. RGBA8 uses premultiplied colour; INDEX8 uses integer nearest sampling followed by a palette-array lookup. Layer streaming and eviction operate on preallocated texture-array layers and update the renderer's resident set. A failed upload/eviction fails closed so the CPU packet builder must use a resident fallback.

The packaged Potreby 0.6.0 executable still has a separate Xlib Pixmap renderer. The GLX backend is wired to the shared DAK frame packet API through `buildAndDrawFrame()`, but the final migration of the package's `Game::run()/drawFight()` loop to the GLX window remains open. Do not count the backend component alone as the complete game-host hookup.

