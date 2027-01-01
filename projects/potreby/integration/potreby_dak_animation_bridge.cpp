#include "potreby_dak_animation_bridge.hpp"

namespace potreby {

DakAnimationBridge::DakAnimationBridge() noexcept {
    (void)dak_game_animation_player_init(&player_);
}

DakGameStatus DakAnimationBridge::start(const DakGameAnimationClip &clip,
                                        std::uint64_t playback_rate_q16) noexcept {
    return dak_game_animation_play(&player_, &clip, playback_rate_q16);
}

DakGameStatus DakAnimationBridge::advance(const DakGameAnimationClip &clip,
                                          std::uint64_t simulation_ticks,
                                          std::uint64_t world_time_scale_q16,
                                          DakGameAnimationPose &pose_out) noexcept {
    return dak_game_animation_advance(&player_, &clip, simulation_ticks,
                                      world_time_scale_q16, &pose_out);
}

DakGameStatus DakAnimationBridge::prefetch(const DakGameAnimationClip &clip,
                                           std::size_t lookahead_frames,
                                           std::uint64_t *asset_ids,
                                           std::size_t asset_capacity,
                                           std::size_t &required_count_out) const noexcept {
    return dak_game_animation_collect_prefetch(&player_, &clip, lookahead_frames,
                                                asset_ids, asset_capacity,
                                                &required_count_out);
}

DakGameStatus DakAnimationBridge::expandRenderSprites(const DakGameAnimationPose &pose,
                                                       const DakGameRenderSprite &actor,
                                                       DakGameRenderSprite *sprites,
                                                       std::size_t sprite_capacity,
                                                       std::size_t &required_count_out) const noexcept {
    return dak_game_render_expand_pose(&actor, &pose, sprites, sprite_capacity,
                                       &required_count_out);
}

DakGameStatus DakAnimationBridge::validateRenderCatalog(
    const DakGameRenderCatalog &catalog) const noexcept {
    return dak_game_render_catalog_validate(&catalog);
}

DakGameStatus DakAnimationBridge::prepareRenderFrame(
    const DakGameAnimationPose &pose,
    const DakGameRenderSprite &actor,
    const DakGameRenderCatalog &catalog,
    const DakGameRenderConfig &config,
    DakGameRenderSprite *sprites,
    std::size_t sprite_capacity,
    DakGameRenderSortKey *sort_keys,
    std::size_t sort_capacity,
    DakGameRenderSortKey *sort_scratch,
    std::size_t scratch_capacity,
    DakGameSpriteInstance *instances,
    std::size_t instance_capacity,
    DakGameRenderBatch *batches,
    std::size_t batch_capacity,
    DakGameRenderReport &report_out) const noexcept {
    std::size_t required_sprites = 0U;
    const DakGameStatus expand_status = expandRenderSprites(
        pose, actor, sprites, sprite_capacity, required_sprites);
    if (expand_status != DAK_GAME_OK) return expand_status;

    return dak_game_render_build_frame(
        &catalog, &config, sprites, required_sprites,
        sort_keys, sort_capacity, sort_scratch, scratch_capacity,
        instances, instance_capacity, batches, batch_capacity, &report_out);
}

DakGameStatus DakAnimationBridge::advanceAndPrepareRenderFrame(
    const DakGameAnimationClip &clip,
    std::uint64_t simulation_ticks,
    std::uint64_t world_time_scale_q16,
    const DakGameRenderSprite &actor,
    const DakGameRenderCatalog &catalog,
    const DakGameRenderConfig &config,
    DakGameAnimationPose &pose_out,
    DakGameRenderSprite *sprites,
    std::size_t sprite_capacity,
    DakGameRenderSortKey *sort_keys,
    std::size_t sort_capacity,
    DakGameRenderSortKey *sort_scratch,
    std::size_t scratch_capacity,
    DakGameSpriteInstance *instances,
    std::size_t instance_capacity,
    DakGameRenderBatch *batches,
    std::size_t batch_capacity,
    DakGameRenderReport &report_out) noexcept {
    const DakGameStatus advance_status = advance(
        clip, simulation_ticks, world_time_scale_q16, pose_out);
    if (advance_status != DAK_GAME_OK) return advance_status;

    return prepareRenderFrame(
        pose_out, actor, catalog, config, sprites, sprite_capacity,
        sort_keys, sort_capacity, sort_scratch, scratch_capacity,
        instances, instance_capacity, batches, batch_capacity, report_out);
}

bool DakAnimationBridge::initialized() const noexcept {
    return player_.initialized == 1U;
}

const DakGameAnimationPlayer &DakAnimationBridge::player() const noexcept {
    return player_;
}

} // namespace potreby
