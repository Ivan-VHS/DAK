#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace potreby {

inline constexpr std::size_t kPotrebyFighterCount = 29;

enum class MotionClip : std::uint8_t {
    Idle, Walk, Run, Dash, Crouch, JumpStart, JumpFlight, JumpLand, Backstep,
    PunchRightHand, PunchLeftHand, KickRightLeg, KickLeftLeg,
    Guard, Parry,
    Combo03, Combo04, Combo05, Combo06, Combo07, Combo08, Combo09, Combo10,
    Special, Ultimate, HitReact, ComboReact, Fall, GetUp, Defeat,
    Taunt, Greeting, Mockery, Count
};

struct MotionPoint {
    float x = 0.0F;
    float y = 0.0F;
};

struct FighterMotionPose {
    float body_lean = 0.0F;
    float body_bob = 0.0F;
    float head_tilt = 0.0F;
    MotionPoint left_elbow{-42.0F, -54.0F};
    MotionPoint left_hand{-49.0F, -34.0F};
    MotionPoint right_elbow{42.0F, -54.0F};
    MotionPoint right_hand{49.0F, -34.0F};
    MotionPoint left_knee{-18.0F, 0.0F};
    MotionPoint left_foot{-25.0F, 28.0F};
    MotionPoint right_knee{18.0F, 0.0F};
    MotionPoint right_foot{25.0F, 28.0F};
};

struct FighterMotionProfile {
    float stride = 1.0F;
    float reach = 1.0F;
    float kick_lift = 1.0F;
    float forward_lean = 1.0F;
    float idle_bob = 1.0F;
    float cadence = 1.0F;
    float guard_height = 1.0F;
    float weight = 1.0F;
};

[[nodiscard]] std::size_t motionFrameCount(MotionClip clip) noexcept;
[[nodiscard]] std::string_view motionClipName(MotionClip clip) noexcept;
[[nodiscard]] FighterMotionProfile motionProfileForFighter(std::size_t fighter_index) noexcept;
[[nodiscard]] MotionClip motionClipForCombat(
    CombatMotion motion, CombatAction action, LimbSide side,
    std::uint8_t combo_length = 0, bool special_move = false,
    bool ultimate_move = false) noexcept;
[[nodiscard]] FighterMotionPose sampleFighterMotion(
    std::size_t fighter_index, MotionClip clip, std::size_t frame_index,
    int facing = 1) noexcept;
[[nodiscard]] bool validateMotionLibrary() noexcept;

} // namespace potreby
