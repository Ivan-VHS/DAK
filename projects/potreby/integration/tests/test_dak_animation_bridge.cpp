#include "potreby_dak_animation_bridge.hpp"

#include <cassert>
#include <cstdint>
#include <cstddef>

int main() {
    DakGameAnimationFrame frames[2]{};
    frames[0].asset_id = 101U;
    frames[0].duration_ticks = 1U;
    frames[0].phase = DAK_GAME_ANIMATION_PHASE_STARTUP;
    frames[1].asset_id = 102U;
    frames[1].duration_ticks = 1U;
    frames[1].phase = DAK_GAME_ANIMATION_PHASE_ACTIVE;

    DakGameAnimationClip clip{};
    clip.struct_size = static_cast<std::uint32_t>(sizeof(clip));
    clip.abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    clip.abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    clip.clip_id = 101U;
    clip.total_duration_ticks = 2U;
    clip.loop_mode = DAK_GAME_ANIMATION_LOOP;
    clip.frames = frames;
    clip.frame_count = 2U;

    potreby::DakAnimationBridge bridge;
    DakGameAnimationPose pose{};
    assert(bridge.initialized());
    assert(bridge.start(clip) == DAK_GAME_OK);
    assert(bridge.advance(clip, 1U, DAK_GAME_ANIMATION_Q16_ONE, pose) == DAK_GAME_OK);
    assert(pose.asset_id == 102U);
    assert(pose.phase == DAK_GAME_ANIMATION_PHASE_ACTIVE);

    DakGameRenderSprite actor{};
    actor.scale_x_q16 = DAK_GAME_RENDER_Q16_ONE;
    actor.scale_y_q16 = DAK_GAME_RENDER_Q16_ONE;
    actor.local_scale_x_q16 = DAK_GAME_RENDER_Q16_ONE;
    actor.local_scale_y_q16 = DAK_GAME_RENDER_Q16_ONE;
    actor.tint_argb = UINT32_C(0xffffffff);
    DakGameRenderSprite render_sprites[1]{};
    std::size_t required = 0U;
    assert(bridge.expandRenderSprites(pose, actor, render_sprites, 1U, required) == DAK_GAME_OK);
    assert(required == 1U);
    assert(render_sprites[0].asset_id == 102U);
    assert(render_sprites[0].layer == 0);

    assert(bridge.start(clip) == DAK_GAME_OK);

    /* A frame-level call must connect authoritative animation to actual draw packets. */
    DakGameRenderPage page{};
    page.page_id = 1U;
    page.texture_set_id = 1U;
    page.texture_layer = 0U;
    page.width = 256U;
    page.height = 256U;
    page.mip_levels = 1U;
    page.alpha_mode = DAK_RENDER_ALPHA_OPAQUE;
    page.resident = 1U;

    DakGameRenderFrame atlas_frames[3]{};
    atlas_frames[0].asset_id = 101U;
    atlas_frames[0].page_id = 1U;
    atlas_frames[0].width = 16U;
    atlas_frames[0].height = 16U;
    atlas_frames[1] = atlas_frames[0];
    atlas_frames[1].asset_id = 102U;
    atlas_frames[1].x = 16U;
    atlas_frames[2] = atlas_frames[0];
    atlas_frames[2].asset_id = 999U;
    atlas_frames[2].x = 32U;

    DakGameRenderCatalog catalog{atlas_frames, 3U, &page, 1U, 999U};
    DakGameRenderConfig render_config{};
    render_config.struct_size = static_cast<std::uint32_t>(sizeof(render_config));
    render_config.abi_major = DAK_GAME_RENDER_ABI_MAJOR;
    render_config.abi_minor = DAK_GAME_RENDER_ABI_MINOR;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_OK);

    actor.layer = 3;
    actor.blend_mode = DAK_RENDER_OPAQUE;
    actor.sampler = DAK_RENDER_NEAREST;

    DakGameRenderSprite frame_sprites[2]{};
    DakGameRenderSortKey sort_keys[2]{};
    DakGameRenderSortKey sort_scratch[2]{};
    DakGameSpriteInstance instances[2]{};
    DakGameRenderBatch batches[2]{};
    DakGameRenderReport report{};

    /* A too-small host buffer reports the required count, but still returns the pose. */
    assert(bridge.advanceAndPrepareRenderFrame(
        clip, 1U, DAK_GAME_ANIMATION_Q16_ONE, actor, catalog, render_config,
        pose, nullptr, 0U, sort_keys, 2U, sort_scratch, 2U,
        instances, 2U, batches, 2U, report) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(pose.asset_id == 102U);
    assert(bridge.prepareRenderFrame(
        pose, actor, catalog, render_config, frame_sprites, 2U,
        sort_keys, 2U, sort_scratch, 2U, instances, 2U, batches, 2U,
        report) == DAK_GAME_OK);
    assert(report.instance_count == 1U);
    assert(report.batch_count == 1U);
    assert(instances[0].asset_id == 102U);
    assert(instances[0].resolved_asset_id == 102U);

    /* Hitstop freezes animation presentation while the authoritative sim may tick. */
    const std::uint64_t frozen_frame = pose.frame_index;
    assert(bridge.advanceAndPrepareRenderFrame(
        clip, 4U, 0U, actor, catalog, render_config,
        pose, frame_sprites, 2U, sort_keys, 2U, sort_scratch, 2U,
        instances, 2U, batches, 2U, report) == DAK_GAME_OK);
    assert(pose.frame_index == frozen_frame);
    assert(instances[0].resolved_asset_id == 102U);
    return 0;
}
