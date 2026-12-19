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

    DakGameRenderFrame render_frames[1]{};
    render_frames[0].asset_id = 102U;
    render_frames[0].page_id = 1U;
    render_frames[0].width = 16U;
    render_frames[0].height = 16U;
    render_frames[0].pivot_x_q16 = 8 * DAK_GAME_RENDER_Q16_ONE;
    render_frames[0].pivot_y_q16 = 16 * DAK_GAME_RENDER_Q16_ONE;
    DakGameRenderPage render_pages[1]{};
    render_pages[0].page_id = 1U;
    render_pages[0].texture_set_id = 1U;
    render_pages[0].width = 32U;
    render_pages[0].height = 32U;
    render_pages[0].mip_levels = 1U;
    render_pages[0].alpha_mode = DAK_RENDER_ALPHA_OPAQUE;
    render_pages[0].resident = 1U;
    const DakGameRenderCatalog render_catalog{
        render_frames, 1U, render_pages, 1U, 102U
    };
    assert(bridge.validateRenderCatalog(render_catalog) == DAK_GAME_OK);

    DakGameRenderConfig render_config{};
    render_config.struct_size = static_cast<std::uint32_t>(sizeof(render_config));
    render_config.abi_major = DAK_GAME_RENDER_ABI_MAJOR;
    render_config.abi_minor = DAK_GAME_RENDER_ABI_MINOR;

    DakGameRenderSortKey sort_keys[1]{};
    DakGameRenderSortKey sort_scratch[1]{};
    DakGameSpriteInstance instances[1]{};
    DakGameRenderBatch batches[1]{};
    DakGameRenderReport report{};

    /* Rewind so the next authoritative tick selects the active frame. */
    assert(bridge.start(clip) == DAK_GAME_OK);
    assert(bridge.advanceAndPrepareRenderFrame(
        clip, 1U, DAK_GAME_ANIMATION_Q16_ONE, actor, render_catalog, render_config,
        pose, nullptr, 0U, sort_keys, 1U, sort_scratch, 1U,
        instances, 1U, batches, 1U, report) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(pose.asset_id == 102U);

    /* A too-small sprite buffer can be retried without advancing simulation twice. */
    assert(bridge.prepareRenderFrame(
        pose, actor, render_catalog, render_config,
        render_sprites, 1U, sort_keys, 1U, sort_scratch, 1U,
        instances, 1U, batches, 1U, report) == DAK_GAME_OK);
    assert(report.instance_count == 1U && report.batch_count == 1U);
    assert(instances[0].asset_id == 102U);
    assert(instances[0].resolved_asset_id == 102U);

    /* Hitstop freezes presentation animation while combat ticks remain authoritative. */
    const std::uint64_t frozen_frame = pose.frame_index;
    assert(bridge.advanceAndPrepareRenderFrame(
        clip, 4U, 0U, actor, render_catalog, render_config,
        pose, render_sprites, 1U, sort_keys, 1U, sort_scratch, 1U,
        instances, 1U, batches, 1U, report) == DAK_GAME_OK);
    assert(pose.frame_index == frozen_frame);
    assert(instances[0].resolved_asset_id == 102U);
    return 0;
}
