# Potreby ↔ DAK animation adapter

The common implementation is owned by DAK:

- C ABI: include/dak/game/animation.h
- Runtime: src/game_animation.c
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

Use prefetch() before the anticipated frame transition. It returns asset identities only; the host asset service schedules bounded loading, cache residency, eviction and decode. Never block a simulation tick waiting for storage or a GPU upload.

This adapter and its standalone C++ link-test are integrated into the DAK repository and CI. The source package used by the current Potreby X11 prototype is still a compressed snapshot; binding the adapter into that packaged executable's render loop is explicitly not claimed complete by this integration increment.
