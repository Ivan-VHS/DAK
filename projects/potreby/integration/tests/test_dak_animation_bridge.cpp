#include "potreby_dak_animation_bridge.hpp"

#include <cassert>
#include <cstdint>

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
    return 0;
}
