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

The catalog distinguishes RGBA8 and indexed INDEX8 pages. INDEX8 is always sampled as a discrete index, then resolved through the frame/sprite palette ID; filtering numeric indices as colours is forbidden. Pixel-art frames use nearest sampling and optional world-anchor snap. Linear RGBA uses texel-centre UVs; mipmapped content needs explicit mip-safe edge extrusion. Transparent pages use premultiplied-alpha colour data.

This is still the backend-neutral packet/ABI layer. The packaged X11 host must consume the packets and own the GPU context, texture-array uploads, palette lookup resource, shader/depth/blend state, streaming/eviction and screenshot/performance qualification.

Use prefetch() before the anticipated frame transition. It returns asset identities only; the host asset service schedules bounded loading, cache residency, eviction and decode. Never block a simulation tick waiting for storage or a GPU upload.

This adapter and its standalone C++ link-test are integrated into the DAK repository and CI. The source package used by the current Potreby X11 prototype is still a compressed snapshot; binding the adapter into that packaged executable's render loop is explicitly not claimed complete by this integration increment.

## Unified per-frame bridge

Use `advanceAndPrepareRenderFrame` to advance the presentation pose with authoritative simulation ticks and immediately build its render packet. It expands composite frames, resolves asset/page metadata and fills caller-owned instance/batch arrays. A zero time scale freezes animation during hitstop without freezing combat state.

On `DAK_GAME_BUFFER_TOO_SMALL`, retain the returned pose, resize the caller-owned buffers outside the frame loop and call `prepareRenderFrame` again. Do not advance the same simulation ticks twice.

For transparent layers, the packet builder sorts far-to-near and keeps stable authored order at equal depth; it does not trade alpha correctness for texture-set batching.


## Approved vector fighter presentation in the native host

The Qt 6 native host embeds `apps/potreby/art/ivan-axis-7.svg` and `apps/potreby/art/mora-loom-3.svg` through `host/qt/potreby_art.qrc`. Qt SVG renders those exact source masters in both the fighter-select cards and the live match window; there is no separately copied or manually renamed art file.

The public native roster is deliberately limited to the two identities approved by `apps/potreby/visual/standard.v1.ru.md`: AXIS-7 and LOOM-3. The older catalogue entries remain migration data, not selectable placeholder fighters.

Presentation transforms sample the authoritative `PotrebyFighterState` and 60 Hz match frame: idle drift, attack anticipation/active/recovery, hitstun, blockstun and KO. Contact shadows stay floor-anchored. Attack trails and defensive/impact marks are short state-bounded overlays; they do not replace or cover the underlying fighter silhouette. The host smoke test enters gameplay, renders a frame and requires both approved vector fighters to be drawn.

The HYR world, collision broad phase, fixed-step clock and canonical hash remain unchanged as gameplay authorities. For AXIS-7 and LOOM-3 only, the old solid-colour HYR sprite rectangles are transparent so they cannot appear as duplicate blocks beneath the Qt SVG artwork. The software renderer and animation-atlas API remain available for other presentation use.
