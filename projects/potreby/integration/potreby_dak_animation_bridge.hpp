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
    /*
     * Convert one immutable animation pose into a complete CPU draw packet.
     * All output and sort buffers are caller-owned and may be grown outside
     * the frame loop when DAK_GAME_BUFFER_TOO_SMALL is returned.
     */
    DakGameStatus prepareRenderFrame(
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
        DakGameRenderReport &report_out) const noexcept;

    /*
     * Advances presentation from authoritative simulation ticks and builds
     * its packet. If a destination buffer is too small, pose_out and player
     * state are still current; retry prepareRenderFrame after resizing buffers
     * rather than advancing the same simulation ticks again.
     */
    DakGameStatus advanceAndPrepareRenderFrame(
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
        DakGameRenderReport &report_out) noexcept;

    bool initialized() const noexcept;
    const DakGameAnimationPlayer &player() const noexcept;

private:
    DakGameAnimationPlayer player_{};
};

} // namespace potreby

#endif
