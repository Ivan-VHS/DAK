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

bool DakAnimationBridge::initialized() const noexcept {
    return player_.initialized == 1U;
}

const DakGameAnimationPlayer &DakAnimationBridge::player() const noexcept {
    return player_;
}

} // namespace potreby
