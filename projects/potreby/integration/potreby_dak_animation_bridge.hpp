#ifndef POTREBY_DAK_ANIMATION_BRIDGE_HPP
#define POTREBY_DAK_ANIMATION_BRIDGE_HPP

#include <dak/game/animation.h>
#include <dak/game/render.h>

#include <cstddef>
#include <cstdint>

namespace potreby {

/* C++20 host adapter; clip/frame storage remains owned by Potreby's asset catalog. */
class DakAnimationBridge final {
public:
    DakAnimationBridge() noexcept;

    DakGameStatus start(const DakGameAnimationClip &clip,
                        std::uint64_t playback_rate_q16 = DAK_GAME_ANIMATION_Q16_ONE) noexcept;
    DakGameStatus advance(const DakGameAnimationClip &clip,
                          std::uint64_t simulation_ticks,
                          std::uint64_t world_time_scale_q16,
                          DakGameAnimationPose &pose_out) noexcept;
    DakGameStatus prefetch(const DakGameAnimationClip &clip,
                           std::size_t lookahead_frames,
                           std::uint64_t *asset_ids,
                           std::size_t asset_capacity,
                           std::size_t &required_count_out) const noexcept;
    DakGameStatus expandRenderSprites(const DakGameAnimationPose &pose,
                                      const DakGameRenderSprite &actor,
                                      DakGameRenderSprite *sprites,
                                      std::size_t sprite_capacity,
                                      std::size_t &required_count_out) const noexcept;
    DakGameStatus validateRenderCatalog(const DakGameRenderCatalog &catalog) const noexcept;

    bool initialized() const noexcept;
    const DakGameAnimationPlayer &player() const noexcept;

private:
    DakGameAnimationPlayer player_{};
};

} // namespace potreby

#endif
