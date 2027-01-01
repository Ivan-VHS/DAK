#include "fighter_motion.hpp"

#include <algorithm>
#include <cmath>

namespace potreby {
namespace {

constexpr std::size_t clipIndex(MotionClip clip) noexcept
{
    return static_cast<std::size_t>(clip);
}

constexpr std::array<std::size_t, clipIndex(MotionClip::Count)> kFrameCounts{{
    8, 8, 8, 6, 4, 4, 6, 4, 6,
    6, 6, 8, 8, 6, 6,
    6, 7, 8, 9, 10, 11, 12, 13,
    12, 16, 4, 5, 8, 8, 10, 8, 8, 8
}};

constexpr std::array<std::string_view, clipIndex(MotionClip::Count)> kClipNames{{
    "idle", "walk", "run", "dash", "crouch", "jump_start", "jump_flight",
    "jump_land", "backstep", "punch_right_hand", "punch_left_hand",
    "kick_right_leg", "kick_left_leg", "guard", "parry",
    "combo_03", "combo_04", "combo_05", "combo_06", "combo_07",
    "combo_08", "combo_09", "combo_10", "special", "ultimate",
    "hit_react", "combo_react", "fall", "get_up", "defeat",
    "taunt", "greeting", "mockery"
}};

// Each fighter keeps an individual movement signature while sharing one
// deterministic rig contract. Values are in a restrained, human-scale range.
constexpr std::array<FighterMotionProfile, kPotrebyFighterCount> kProfiles{{
    {1.00F, 1.00F, 1.00F, 1.00F, 1.00F, 1.00F, 1.00F, 1.00F}, // VAYN
    {1.15F, 1.05F, 1.10F, 0.90F, 1.15F, 1.12F, 1.08F, 0.92F}, // MORVA
    {0.92F, 1.08F, 0.92F, 1.04F, 0.80F, 1.15F, 1.00F, 0.96F}, // KAIRO
    {0.96F, 0.98F, 1.00F, 0.94F, 0.88F, 0.96F, 1.18F, 1.08F}, // VYRA
    {0.65F, 1.02F, 0.72F, 1.15F, 0.42F, 0.72F, 1.24F, 1.48F}, // RUNE
    {0.70F, 1.12F, 0.82F, 1.18F, 0.48F, 0.78F, 1.08F, 1.38F}, // BRIX
    {1.20F, 1.08F, 1.14F, 0.76F, 0.88F, 1.20F, 0.95F, 0.86F}, // SHADE
    {0.84F, 0.94F, 0.84F, 0.92F, 0.86F, 1.04F, 1.12F, 1.02F}, // KREO
    {0.90F, 1.04F, 0.94F, 0.92F, 0.80F, 0.90F, 1.18F, 0.98F}, // VEXA
    {1.22F, 1.03F, 1.16F, 0.82F, 1.12F, 1.20F, 0.96F, 0.84F}, // LYRA
    {1.08F, 1.12F, 0.96F, 0.98F, 1.02F, 1.12F, 0.98F, 0.96F}, // MARZ
    {1.02F, 1.02F, 1.14F, 0.84F, 0.78F, 1.04F, 1.04F, 0.92F}, // NYX
    {0.62F, 1.14F, 0.70F, 1.22F, 0.38F, 0.70F, 1.24F, 1.56F}, // BORO
    {1.28F, 1.16F, 1.08F, 0.86F, 1.18F, 1.28F, 0.92F, 0.88F}, // MAKO
    {0.74F, 1.18F, 0.82F, 1.12F, 0.52F, 0.78F, 1.12F, 1.34F}, // GRIP
    {1.30F, 1.02F, 1.20F, 0.78F, 1.20F, 1.28F, 0.92F, 0.82F}, // DUKA
    {0.86F, 0.98F, 0.92F, 0.94F, 0.82F, 0.96F, 1.12F, 1.02F}, // KLO
    {1.25F, 1.08F, 1.24F, 0.82F, 1.12F, 1.24F, 0.96F, 0.84F}, // ILIX
    {0.58F, 1.18F, 0.62F, 1.24F, 0.28F, 0.62F, 1.28F, 1.68F}, // HELIX
    {0.60F, 1.22F, 0.66F, 1.26F, 0.32F, 0.66F, 1.16F, 1.62F}, // BRUT
    {1.22F, 1.08F, 1.18F, 0.78F, 0.96F, 1.20F, 0.94F, 0.92F}, // VANTA
    {0.68F, 1.02F, 0.74F, 1.16F, 0.46F, 0.76F, 1.30F, 1.32F}, // NULL
    {0.94F, 1.06F, 0.98F, 0.96F, 0.88F, 0.96F, 1.08F, 1.00F}, // SAINT
    {1.18F, 0.98F, 1.12F, 0.82F, 1.08F, 1.16F, 0.96F, 0.86F}, // FRAY
    {1.06F, 1.06F, 0.96F, 0.94F, 0.92F, 1.10F, 1.00F, 0.92F}, // LUX
    {0.92F, 1.10F, 1.08F, 0.90F, 0.88F, 1.02F, 1.14F, 1.04F}, // KLYRA
    {0.66F, 1.16F, 0.72F, 1.18F, 0.40F, 0.72F, 1.22F, 1.50F}, // TORQ
    {1.26F, 1.18F, 1.04F, 0.88F, 1.14F, 1.24F, 0.92F, 0.90F}, // RIOT
    {0.84F, 1.04F, 0.90F, 0.98F, 0.74F, 0.92F, 1.16F, 1.12F}  // OXIDE
}};

constexpr float kPi = 3.14159265358979323846F;

float clamp01(float value) noexcept
{
    return std::clamp(value, 0.0F, 1.0F);
}

float smooth(float value) noexcept
{
    const float t = clamp01(value);
    return t * t * (3.0F - 2.0F * t);
}

void setArm(FighterMotionPose& pose, bool right, MotionPoint elbow,
            MotionPoint hand) noexcept
{
    if (right) {
        pose.right_elbow = elbow;
        pose.right_hand = hand;
    } else {
        pose.left_elbow = elbow;
        pose.left_hand = hand;
    }
}

void setLeg(FighterMotionPose& pose, bool right, MotionPoint knee,
            MotionPoint foot) noexcept
{
    if (right) {
        pose.right_knee = knee;
        pose.right_foot = foot;
    } else {
        pose.left_knee = knee;
        pose.left_foot = foot;
    }
}

MotionClip comboClip(std::uint8_t combo_length) noexcept
{
    if (combo_length < 3U || combo_length > 10U) return MotionClip::PunchRightHand;
    return static_cast<MotionClip>(
        clipIndex(MotionClip::Combo03) + static_cast<std::size_t>(combo_length - 3U));
}

} // namespace

std::size_t motionFrameCount(MotionClip clip) noexcept
{
    const std::size_t index = clipIndex(clip);
    return index < kFrameCounts.size() ? kFrameCounts[index] : 0U;
}

std::string_view motionClipName(MotionClip clip) noexcept
{
    const std::size_t index = clipIndex(clip);
    return index < kClipNames.size() ? kClipNames[index] : std::string_view{"unknown"};
}

FighterMotionProfile motionProfileForFighter(std::size_t fighter_index) noexcept
{
    return fighter_index < kProfiles.size() ? kProfiles[fighter_index] : FighterMotionProfile{};
}

MotionClip motionClipForCombat(CombatMotion motion, CombatAction action, LimbSide side,
                               std::uint8_t combo_length, bool special_move,
                               bool ultimate_move) noexcept
{
    if (ultimate_move) return MotionClip::Ultimate;
    if (special_move) return MotionClip::Special;
    if (combo_length >= 3U && combo_length <= 10U) return comboClip(combo_length);
    switch (motion) {
    case CombatMotion::Idle: return MotionClip::Idle;
    case CombatMotion::Advancing: return MotionClip::Walk;
    case CombatMotion::Running: return MotionClip::Run;
    case CombatMotion::Retreating: return MotionClip::Backstep;
    case CombatMotion::JumpStarting: return MotionClip::JumpStart;
    case CombatMotion::Jumping: return MotionClip::JumpFlight;
    case CombatMotion::JumpLanding: return MotionClip::JumpLand;
    case CombatMotion::Dashing: return MotionClip::Dash;
    case CombatMotion::Crouching: return MotionClip::Crouch;
    case CombatMotion::Attacking:
        if (action == CombatAction::Foot)
            return side == LimbSide::Right ? MotionClip::KickRightLeg : MotionClip::KickLeftLeg;
        return side == LimbSide::Right ? MotionClip::PunchRightHand : MotionClip::PunchLeftHand;
    case CombatMotion::Guarding: return MotionClip::Guard;
    case CombatMotion::Parrying: return MotionClip::Parry;
    case CombatMotion::Falling: return MotionClip::Fall;
    case CombatMotion::Hitstun: return MotionClip::HitReact;
    case CombatMotion::Recovering: return MotionClip::GetUp;
    case CombatMotion::Knockout: return MotionClip::Defeat;
    }
    return MotionClip::Idle;
}

FighterMotionPose sampleFighterMotion(std::size_t fighter_index, MotionClip clip,
                                      std::size_t frame_index, int facing) noexcept
{
    const FighterMotionProfile profile = motionProfileForFighter(fighter_index);
    const std::size_t count = std::max<std::size_t>(1U, motionFrameCount(clip));
    const std::size_t bounded_frame = std::min(frame_index, count - 1U);
    const float t = count <= 1U ? 0.0F :
        static_cast<float>(bounded_frame) / static_cast<float>(count - 1U);
    const float phase = static_cast<float>(bounded_frame) /
        static_cast<float>(count) * 2.0F * kPi;
    const float oscillation = std::sin(phase);
    const float half_oscillation = std::sin(phase + kPi * 0.5F);
    const float lead = profile.reach * profile.forward_lean;
    const float stride = profile.stride;
    const float lift = profile.kick_lift;
    const float attack_in = smooth(t / 0.32F);
    const float attack_out = 1.0F - smooth((t - 0.62F) / 0.38F);
    const float attack = std::min(attack_in, attack_out);
    const float recoil = std::sin(t * kPi);

    FighterMotionPose pose{};
    pose.body_bob = oscillation * profile.idle_bob * 2.2F;
    pose.left_elbow = {-42.0F, -56.0F - profile.guard_height * 2.0F};
    pose.left_hand = {-42.0F, -82.0F - profile.guard_height * 2.0F};
    pose.right_elbow = {42.0F, -56.0F - profile.guard_height * 2.0F};
    pose.right_hand = {42.0F, -82.0F - profile.guard_height * 2.0F};
    pose.left_knee = {-18.0F, 0.0F};
    pose.left_foot = {-25.0F, 28.0F};
    pose.right_knee = {18.0F, 0.0F};
    pose.right_foot = {25.0F, 28.0F};

    switch (clip) {
    case MotionClip::Idle:
        pose.body_bob = oscillation * profile.idle_bob * 2.0F;
        pose.body_lean = half_oscillation * 1.3F;
        pose.left_elbow.y -= oscillation * 2.0F;
        pose.right_elbow.y += oscillation * 2.0F;
        pose.left_hand.y -= oscillation * 2.0F;
        pose.right_hand.y += oscillation * 2.0F;
        pose.left_foot.x -= half_oscillation * stride * 2.0F;
        pose.right_foot.x += half_oscillation * stride * 2.0F;
        break;
    case MotionClip::Walk: {
        const float swing = oscillation * 13.0F * stride;
        pose.body_bob = std::abs(oscillation) * 2.0F * profile.idle_bob;
        pose.body_lean = 2.5F * profile.forward_lean;
        pose.left_knee = {-18.0F - swing * 0.25F, 2.0F + std::max(0.0F, swing) * 0.12F};
        pose.right_knee = {18.0F + swing * 0.25F, 2.0F + std::max(0.0F, -swing) * 0.12F};
        pose.left_foot = {-25.0F - swing, 28.0F - std::max(0.0F, -swing) * 0.42F};
        pose.right_foot = {25.0F + swing, 28.0F - std::max(0.0F, swing) * 0.42F};
        pose.left_elbow.x = -42.0F - swing * 0.45F;
        pose.right_elbow.x = 42.0F - swing * 0.45F;
        pose.left_hand.x = -42.0F - swing * 0.70F;
        pose.right_hand.x = 42.0F - swing * 0.70F;
        break;
    }
    case MotionClip::Run: {
        const float swing = oscillation * 22.0F * stride;
        pose.body_bob = std::abs(oscillation) * 4.0F;
        pose.body_lean = 8.0F * profile.forward_lean;
        pose.left_knee = {-18.0F - swing * 0.18F, -4.0F + std::max(0.0F, swing) * 0.20F};
        pose.right_knee = {18.0F + swing * 0.18F, -4.0F + std::max(0.0F, -swing) * 0.20F};
        pose.left_foot = {-24.0F - swing, 20.0F - std::max(0.0F, -swing) * 0.62F};
        pose.right_foot = {24.0F + swing, 20.0F - std::max(0.0F, swing) * 0.62F};
        pose.left_elbow = {-40.0F - swing * 0.55F, -58.0F + std::abs(swing) * 0.12F};
        pose.right_elbow = {40.0F - swing * 0.55F, -58.0F + std::abs(swing) * 0.12F};
        pose.left_hand = {-36.0F - swing * 0.75F, -84.0F};
        pose.right_hand = {36.0F - swing * 0.75F, -84.0F};
        break;
    }
    case MotionClip::Dash:
        pose.body_lean = 14.0F * profile.forward_lean;
        pose.body_bob = -2.0F + std::abs(oscillation) * 2.0F;
        pose.left_elbow = {-44.0F, -64.0F};
        pose.right_elbow = {46.0F, -52.0F};
        pose.left_hand = {-52.0F, -88.0F};
        pose.right_hand = {58.0F, -64.0F};
        pose.left_knee = {-30.0F, -2.0F};
        pose.right_knee = {30.0F, 4.0F};
        pose.left_foot = {-55.0F * stride, 26.0F};
        pose.right_foot = {50.0F * stride, 18.0F};
        break;
    case MotionClip::Crouch:
        pose.body_bob = 12.0F + oscillation;
        pose.body_lean = 3.0F;
        pose.left_elbow = {-38.0F, -43.0F};
        pose.right_elbow = {38.0F, -43.0F};
        pose.left_hand = {-35.0F, -62.0F};
        pose.right_hand = {35.0F, -62.0F};
        pose.left_knee = {-30.0F, 12.0F};
        pose.right_knee = {30.0F, 12.0F};
        pose.left_foot = {-42.0F, 28.0F};
        pose.right_foot = {42.0F, 28.0F};
        break;
    case MotionClip::JumpStart:
        pose.body_bob = 10.0F * (1.0F - t);
        pose.left_knee.y = 7.0F * (1.0F - t);
        pose.right_knee.y = 7.0F * (1.0F - t);
        pose.left_foot.y = 28.0F - 9.0F * t;
        pose.right_foot.y = 28.0F - 9.0F * t;
        pose.left_hand.y = -78.0F - 10.0F * t;
        pose.right_hand.y = -78.0F - 10.0F * t;
        break;
    case MotionClip::JumpFlight:
        pose.body_bob = -7.0F + std::sin(t * kPi) * 3.0F;
        pose.left_knee = {-22.0F, -12.0F};
        pose.right_knee = {22.0F, -12.0F};
        pose.left_foot = {-35.0F, 4.0F};
        pose.right_foot = {35.0F, 4.0F};
        pose.left_elbow = {-50.0F, -86.0F};
        pose.right_elbow = {50.0F, -86.0F};
        pose.left_hand = {-58.0F, -112.0F};
        pose.right_hand = {58.0F, -112.0F};
        break;
    case MotionClip::JumpLand:
        pose.body_bob = 12.0F * t;
        pose.left_knee.y = 14.0F * t;
        pose.right_knee.y = 14.0F * t;
        pose.left_foot.y = 28.0F;
        pose.right_foot.y = 28.0F;
        break;
    case MotionClip::Backstep: {
        const float swing = oscillation * 12.0F * stride;
        pose.body_lean = -5.0F;
        pose.left_knee.x += swing * 0.3F;
        pose.right_knee.x -= swing * 0.3F;
        pose.left_foot.x += swing;
        pose.right_foot.x -= swing;
        pose.left_hand.x += swing * 0.55F;
        pose.right_hand.x -= swing * 0.55F;
        break;
    }
    case MotionClip::PunchRightHand:
    case MotionClip::PunchLeftHand: {
        const bool right = clip == MotionClip::PunchRightHand;
        const float forward = 54.0F + 37.0F * lead * attack;
        const MotionPoint elbow{right ? 40.0F + 10.0F * attack : 18.0F + 8.0F * attack,
                                -62.0F + 5.0F * (1.0F - attack)};
        const MotionPoint hand{forward, -75.0F + 3.0F * (1.0F - attack)};
        setArm(pose, right, elbow, hand);
        setArm(pose, !right,
               {right ? -41.0F : 41.0F, -70.0F},
               {right ? -42.0F : 42.0F, -96.0F});
        pose.body_lean = 12.0F * profile.forward_lean * attack;
        pose.body_bob = -2.0F * attack + recoil * 1.5F;
        pose.left_knee.x -= 3.0F * attack;
        pose.right_knee.x += 3.0F * attack;
        break;
    }
    case MotionClip::KickRightLeg:
    case MotionClip::KickLeftLeg: {
        const bool right = clip == MotionClip::KickRightLeg;
        const MotionPoint knee{right ? 31.0F + 10.0F * attack : 10.0F + 6.0F * attack,
                               -10.0F - lift * 20.0F * attack};
        const MotionPoint foot{47.0F + 61.0F * lead * attack,
                               23.0F - lift * 57.0F * attack};
        setLeg(pose, right, knee, foot);
        if (right) {
            pose.left_knee = {-20.0F, 7.0F};
            pose.left_foot = {-30.0F, 28.0F};
        } else {
            pose.right_knee = {20.0F, 7.0F};
            pose.right_foot = {30.0F, 28.0F};
        }
        pose.body_lean = -5.0F + 9.0F * attack;
        pose.left_hand = {-44.0F, -92.0F};
        pose.right_hand = {44.0F, -92.0F};
        break;
    }
    case MotionClip::Guard:
        pose.left_elbow = {-43.0F, -65.0F};
        pose.right_elbow = {43.0F, -65.0F};
        pose.left_hand = {-34.0F, -101.0F};
        pose.right_hand = {34.0F, -101.0F};
        pose.body_lean = -1.5F;
        break;
    case MotionClip::Parry:
        pose.left_elbow = {-40.0F, -69.0F};
        pose.left_hand = {-31.0F, -101.0F};
        pose.right_elbow = {48.0F, -61.0F};
        pose.right_hand = {76.0F, -77.0F};
        pose.body_lean = -2.0F + 5.0F * attack;
        break;
    case MotionClip::Combo03:
    case MotionClip::Combo04:
    case MotionClip::Combo05:
    case MotionClip::Combo06:
    case MotionClip::Combo07:
    case MotionClip::Combo08:
    case MotionClip::Combo09:
    case MotionClip::Combo10: {
        const bool right = (bounded_frame % 2U) == 0U;
        const float punch = 32.0F + 42.0F * std::sin(t * kPi);
        setArm(pose, right, {right ? 48.0F : 23.0F, -60.0F},
               {52.0F + punch * 0.55F, -77.0F});
        setArm(pose, !right, {right ? -42.0F : 43.0F, -70.0F},
               {right ? -44.0F : 45.0F, -94.0F});
        pose.left_foot.x -= oscillation * 9.0F * stride;
        pose.right_foot.x += oscillation * 9.0F * stride;
        pose.body_lean = 7.0F + 6.0F * std::sin(t * kPi);
        break;
    }
    case MotionClip::Special:
    case MotionClip::Ultimate:
        pose.body_lean = 10.0F * profile.forward_lean * std::sin(t * kPi);
        pose.body_bob = -5.0F * std::sin(t * kPi);
        pose.left_elbow = {-56.0F - 8.0F * attack, -80.0F};
        pose.right_elbow = {56.0F + 8.0F * attack, -80.0F};
        pose.left_hand = {-72.0F - 14.0F * attack, -104.0F};
        pose.right_hand = {72.0F + 14.0F * attack, -104.0F};
        pose.left_foot = {-42.0F - 12.0F * attack, 27.0F};
        pose.right_foot = {42.0F + 12.0F * attack, 27.0F};
        break;
    case MotionClip::HitReact:
    case MotionClip::ComboReact:
        pose.body_lean = -16.0F * recoil;
        pose.body_bob = -3.0F * recoil;
        pose.left_elbow = {-58.0F, -48.0F};
        pose.right_elbow = {58.0F, -48.0F};
        pose.left_hand = {-75.0F, -66.0F};
        pose.right_hand = {75.0F, -66.0F};
        pose.left_foot = {-39.0F, 25.0F};
        pose.right_foot = {38.0F, 24.0F};
        break;
    case MotionClip::Fall:
        pose.body_lean = -26.0F * t;
        pose.body_bob = 17.0F * t;
        pose.left_elbow = {-65.0F, -36.0F};
        pose.right_elbow = {65.0F, -39.0F};
        pose.left_hand = {-82.0F, -22.0F};
        pose.right_hand = {82.0F, -25.0F};
        pose.left_knee = {-37.0F, 12.0F};
        pose.right_knee = {34.0F, 7.0F};
        pose.left_foot = {-59.0F, 28.0F};
        pose.right_foot = {60.0F, 24.0F};
        break;
    case MotionClip::GetUp:
        pose.body_bob = 18.0F * (1.0F - t);
        pose.body_lean = -10.0F * (1.0F - t);
        pose.left_knee = {-30.0F + 12.0F * t, 12.0F * (1.0F - t)};
        pose.right_knee = {30.0F - 12.0F * t, 12.0F * (1.0F - t)};
        pose.left_foot = {-42.0F + 16.0F * t, 28.0F};
        pose.right_foot = {42.0F - 16.0F * t, 28.0F};
        pose.left_hand = {-52.0F, -46.0F - 38.0F * t};
        pose.right_hand = {52.0F, -46.0F - 38.0F * t};
        break;
    case MotionClip::Defeat:
        pose.body_lean = -10.0F - 23.0F * t;
        pose.body_bob = 8.0F + 19.0F * t;
        pose.left_elbow = {-57.0F, -45.0F + 18.0F * t};
        pose.right_elbow = {57.0F, -45.0F + 18.0F * t};
        pose.left_hand = {-73.0F, -55.0F + 35.0F * t};
        pose.right_hand = {73.0F, -55.0F + 35.0F * t};
        pose.left_knee = {-32.0F, 8.0F + 14.0F * t};
        pose.right_knee = {32.0F, 8.0F + 14.0F * t};
        pose.left_foot = {-55.0F, 28.0F};
        pose.right_foot = {56.0F, 28.0F};
        break;
    case MotionClip::Taunt:
        pose.left_elbow = {-45.0F, -67.0F};
        pose.left_hand = {-46.0F, -93.0F};
        pose.right_elbow = {51.0F, -71.0F};
        pose.right_hand = {65.0F, -111.0F + 5.0F * oscillation};
        pose.body_bob = oscillation * profile.idle_bob * 3.0F;
        break;
    case MotionClip::Greeting:
        pose.left_elbow = {-48.0F, -70.0F};
        pose.left_hand = {-59.0F, -108.0F + 7.0F * oscillation};
        pose.right_elbow = {39.0F, -63.0F};
        pose.right_hand = {46.0F, -88.0F};
        break;
    case MotionClip::Mockery:
        pose.body_lean = -4.0F + 2.0F * oscillation;
        pose.left_elbow = {-43.0F, -59.0F};
        pose.left_hand = {-54.0F, -89.0F};
        pose.right_elbow = {42.0F, -53.0F};
        pose.right_hand = {64.0F, -59.0F + 6.0F * oscillation};
        pose.left_foot.x -= 3.0F * oscillation;
        pose.right_foot.x += 3.0F * oscillation;
        break;
    case MotionClip::Count:
        break;
    }

    const float facing_sign = facing < 0 ? -1.0F : 1.0F;
    pose.left_elbow.x *= facing_sign;
    pose.left_hand.x *= facing_sign;
    pose.right_elbow.x *= facing_sign;
    pose.right_hand.x *= facing_sign;
    pose.left_knee.x *= facing_sign;
    pose.left_foot.x *= facing_sign;
    pose.right_knee.x *= facing_sign;
    pose.right_foot.x *= facing_sign;
    pose.body_lean *= facing_sign;
    pose.head_tilt *= facing_sign;
    return pose;
}

bool validateMotionLibrary() noexcept
{
    for (const auto count : kFrameCounts) {
        if (count < 4U || count > 16U) return false;
    }
    for (std::size_t index = 0; index < kProfiles.size(); ++index) {
        const auto& profile = kProfiles[index];
        if (profile.stride < 0.4F || profile.stride > 1.5F ||
            profile.reach < 0.8F || profile.reach > 1.3F ||
            profile.kick_lift < 0.6F || profile.kick_lift > 1.3F ||
            profile.weight < 0.75F || profile.weight > 1.8F)
            return false;
        for (std::size_t clip = 0; clip < kFrameCounts.size(); ++clip) {
            const auto pose = sampleFighterMotion(index, static_cast<MotionClip>(clip), 0U, 1);
            const float values[] = {
                pose.body_lean, pose.body_bob, pose.left_elbow.x, pose.left_elbow.y,
                pose.left_hand.x, pose.left_hand.y, pose.right_elbow.x, pose.right_elbow.y,
                pose.right_hand.x, pose.right_hand.y, pose.left_knee.x, pose.left_knee.y,
                pose.left_foot.x, pose.left_foot.y, pose.right_knee.x, pose.right_knee.y,
                pose.right_foot.x, pose.right_foot.y
            };
            for (const float value : values) {
                if (!std::isfinite(value) || std::abs(value) > 150.0F) return false;
            }
        }
    }
    return true;
}

} // namespace potreby
