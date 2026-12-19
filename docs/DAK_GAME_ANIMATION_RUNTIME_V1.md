# DAK Game Animation Runtime v1

**Contract:** dak.game-animation-runtime/v1  
**Owner:** DAK  
**Native implementation:** C17, host/user-space library  
**ABI header:** include/dak/game/animation.h  
**Implementation:** src/game_animation.c  
**Potreby host adapter:** C++20

## Purpose

This module makes animation playback part of the same dak_game_engine library as the deterministic world/simulation core. It replaces a fixed, engine-owned clip table with caller-owned immutable clip descriptions and compact per-actor playback state.

“Unbounded” applies to the number of clips and frames the host can author and address. It does not mean unbounded memory use: each host controls the memory backing its clip data, active players, asset cache and prefetch queue. The runtime does not allocate, load files, submit GPU work or keep a global catalog.

## Runtime model

A DakGameAnimationClip is a view over an immutable frame array. The host may keep any number of clips in its own asset/catalog system and pass a descriptor when a player starts or advances. There is no compile-time MAX_CLIPS or fixed frame-count table in this runtime. The representable frame count is limited only by the host's addressable memory and size_t.

A DakGameAnimationPlayer stores only playback state: clip identity, current frame, elapsed sub-frame time, direction, loop count, playback rate and fractional time remainder. It can be allocated beside each fighter/actor by the host. The player and clip storage are caller-owned.

Playback modes:
- ONCE stops on the final frame and marks the pose completed.
- LOOP wraps to the first frame.
- PING_PONG travels forward and backward without duplicating the endpoints.

Large advances skip complete cycles arithmetically instead of iterating every elapsed frame. State changes are transactional: arithmetic overflow or invalid input leaves the original player unchanged.

## Time, hitstop and fighting-game phases

dak_game_animation_advance accepts simulation ticks and a Q16.16 world-time scale. A zero scale freezes the pose without consuming animation time. Playback rate and world scale are combined with a retained fractional remainder, so repeated slow-time advances do not lose sub-tick progress.

Frames carry semantic phase tags: neutral, anticipation, startup, active, recovery and settle. The tag does not decide hitboxes or damage; Reaper/Potreby combat rules remain authoritative. It gives the presentation layer a stable signal for anticipation, impact emphasis, recovery cues and synchronized effects.

The intended Potreby call cadence is one advance per authoritative 60 Hz simulation tick. Hitstop passes a world-time scale of zero while combat state continues to follow its own rule. This avoids making rendered animation the source of combat truth.

## Anchors, root motion and readability

Every frame can declare:
- support_x_q16 / support_y_q16: the local support point that the host aligns with the fighter's world-space ground/contact anchor;
- draw-only offsets, which do not move the fighter's collision body;
- root-motion deltas, which the host may apply only when its movement policy accepts them;
- a silhouette-preservation flag and a secondary-VFX suppression flag.

The renderer should align the support point to the fighter's floor/stance anchor before drawing. It must not infer world movement from draw offsets. Root motion is explicit data, not an accidental consequence of a sprite changing dimensions.

## Palette and composite artwork

Palette IDs are independent of raster asset IDs. One pose can reuse the same image under a different palette without duplicating the frame art. A frame can be:
- one full raster asset;
- several independently positioned parts;
- a base raster plus layered parts.

Each part has its own asset identity, optional palette override, local transform, layer and blend mode. This accommodates hand-authored key poses alongside modular cloth, hair, glow, dust or equipment pieces. The silhouette flag remains a presentation constraint; secondary detail must not obscure the fighter's primary action contour.

## Streaming boundary

dak_game_animation_collect_prefetch predicts upcoming asset IDs for a caller-selected lookahead window. It first reports the required output size and returns DAK_GAME_BUFFER_TOO_SMALL without partial writes when the caller's buffer cannot hold the complete result.

The function only supplies deterministic hints. It does not perform asynchronous I/O, decompress atlases, evict cache entries or promise that an asset is resident. The Potreby/host asset service owns:
1. resolving asset IDs to package/content records;
2. scheduling bounded reads and decode work;
3. applying cache residency and eviction policy;
4. cancelling stale work when the clip/player changes;
5. reporting missing assets without blocking the simulation thread.

This keeps the simulation hot path independent from storage latency and prevents an “infinite” animation catalog from becoming an infinite resident-memory requirement.

## Ownership and integration

    Potreby / game host
      ├─ Reaper: combat decisions, move data, hitboxes, authoritative 60 Hz tick
      ├─ C++20 DakAnimationBridge: host-facing wrapper
      └─ DAK dak_game_engine
          ├─ deterministic world and render-intent core
          └─ animation clip player and pose/prefetch contract
                  ↓
             host asset cache + renderer

Reaper owns combat policy; DAK owns native animation playback; Potreby owns fighter data, clip descriptors and art references; the renderer owns final composition and presentation. Kernel/device privilege remains outside the game library.

projects/potreby/integration/ contains the C++20 adapter and a link test against the shared C ABI. The adapter passes authoritative tick counts and time scale through without copying the clip catalog. The Potreby source package is still a separately compressed host snapshot: this adapter is verified as a standalone integration boundary, but its final call site in the packaged X11 render loop and a real renderer consuming every pose/part are separate release gates.

## Build and verification

The native CTest is dak-game-animation-stream, linked to the same dak_game_engine static library as dak-game-engine-core. The DAK Game Engine workflow builds both tests with AddressSanitizer and UndefinedBehaviorSanitizer.

The Potreby adapter workflow additionally compiles and links:
- projects/potreby/integration/potreby_dak_animation_bridge.cpp;
- projects/potreby/integration/tests/test_dak_animation_bridge.cpp.

The test suite covers a 1,024-frame clip, loop wrap, ping-pong, one-shot completion, hitstop/time dilation, palette and support-anchor metadata, composite frames, multi-asset prefetch sizing, invalid duration totals and stale clip identity.

## Explicit limits

This increment does not claim:
- a completed atlas/package streamer or automatic eviction service;
- a GPU renderer, Vulkan backend, swapchain or presentation timing;
- a complete animation graph/blend tree, skeletal deformation or motion matching;
- finished frame-by-frame artwork for all Potreby fighters;
- production rollback/netplay, hitbox authoring or animation-driven combat authority.

Those capabilities can consume the stable clip/pose ABI later without creating a second playback engine.
