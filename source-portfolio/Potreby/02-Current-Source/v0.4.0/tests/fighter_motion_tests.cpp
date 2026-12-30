#include "fighter_motion.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}
}

int main()
{
    try {
        using namespace potreby;
        require(validateMotionLibrary(), "all 29 fighter motion profiles must validate");
        require(kPotrebyFighterCount == 29U, "motion library must cover all 29 named fighters");

        const auto rightPunch = motionClipForCombat(
            CombatMotion::Attacking, CombatAction::Hand, LimbSide::Right);
        const auto leftPunch = motionClipForCombat(
            CombatMotion::Attacking, CombatAction::Hand, LimbSide::Left);
        const auto rightKick = motionClipForCombat(
            CombatMotion::Attacking, CombatAction::Foot, LimbSide::Right);
        const auto leftKick = motionClipForCombat(
            CombatMotion::Attacking, CombatAction::Foot, LimbSide::Left);

        require(rightPunch == MotionClip::PunchRightHand,
                "right-hand attack must have its own clip");
        require(leftPunch == MotionClip::PunchLeftHand,
                "left-hand attack must have its own clip");
        require(rightKick == MotionClip::KickRightLeg,
                "right-leg attack must have its own clip");
        require(leftKick == MotionClip::KickLeftLeg,
                "left-leg attack must have its own clip");
        require(motionFrameCount(rightPunch) == motionFrameCount(leftPunch),
                "left/right punch sequences must have aligned frame counts");
        require(motionFrameCount(rightKick) == motionFrameCount(leftKick),
                "left/right kick sequences must have aligned frame counts");

        const auto rightPunchPose = sampleFighterMotion(0U, rightPunch, 3U, 1);
        const auto leftPunchPose = sampleFighterMotion(0U, leftPunch, 3U, 1);
        require(std::abs(rightPunchPose.right_hand.x - leftPunchPose.right_hand.x) > 1.0F,
                "right and left punches must move different limbs");
        const auto rightKickPose = sampleFighterMotion(0U, rightKick, 4U, 1);
        const auto leftKickPose = sampleFighterMotion(0U, leftKick, 4U, 1);
        require(std::abs(rightKickPose.right_foot.x - leftKickPose.right_foot.x) > 1.0F,
                "right and left kicks must move different legs");

        const auto facingRight = sampleFighterMotion(9U, MotionClip::PunchRightHand, 4U, 1);
        const auto facingLeft = sampleFighterMotion(9U, MotionClip::PunchRightHand, 4U, -1);
        require(std::abs(facingRight.right_hand.x + facingLeft.right_hand.x) < 0.001F,
                "facing-left preview must mirror the same anatomical limb");
        require(std::abs(facingRight.right_hand.y - facingLeft.right_hand.y) < 0.001F,
                "mirroring must not alter vertical joint positions");

        require(motionClipForCombat(CombatMotion::JumpStarting, CombatAction::Guard, LimbSide::Right)
                == MotionClip::JumpStart, "jump start state must bind to its own clip");
        require(motionClipForCombat(CombatMotion::JumpLanding, CombatAction::Guard, LimbSide::Right)
                == MotionClip::JumpLand, "jump landing state must bind to its own clip");
        require(motionClipForCombat(CombatMotion::Running, CombatAction::Guard, LimbSide::Right)
                == MotionClip::Run, "running state must bind to run clip");
        require(motionClipForCombat(CombatMotion::Dashing, CombatAction::Guard, LimbSide::Right)
                == MotionClip::Dash, "dash state must bind to dash clip");
        require(motionClipForCombat(CombatMotion::Crouching, CombatAction::Guard, LimbSide::Right)
                == MotionClip::Crouch, "crouch state must bind to crouch clip");
        require(motionClipForCombat(CombatMotion::Parrying, CombatAction::Guard, LimbSide::Right)
                == MotionClip::Parry, "parry state must bind to parry clip");
        require(motionClipForCombat(CombatMotion::Falling, CombatAction::Guard, LimbSide::Right)
                == MotionClip::Fall, "fall state must bind to fall clip");
        require(motionClipForCombat(CombatMotion::Recovering, CombatAction::Guard, LimbSide::Right)
                == MotionClip::GetUp, "recovery state must bind to get-up clip");

        const auto vaynProfile = motionProfileForFighter(0U);
        const auto morvaProfile = motionProfileForFighter(1U);
        const auto boroProfile = motionProfileForFighter(12U);
        require(vaynProfile.stride != morvaProfile.stride,
                "MORVA and VAYN require distinct motion profiles");
        require(boroProfile.weight > vaynProfile.weight,
                "heavy fighter profile must preserve a stronger weight signature");

        for (std::size_t fighter = 0; fighter < kPotrebyFighterCount; ++fighter) {
            for (std::size_t clip = 0; clip < static_cast<std::size_t>(MotionClip::Count); ++clip) {
                const auto motion = static_cast<MotionClip>(clip);
                const auto frameCount = motionFrameCount(motion);
                require(frameCount >= 4U && frameCount <= 16U,
                        "every clip must have a meaningful multi-frame sequence");
                require(motionClipName(motion) != "unknown",
                        "every clip must have a stable machine-readable name");
                for (std::size_t frame = 0; frame < frameCount; ++frame) {
                    const auto a = sampleFighterMotion(fighter, motion, frame, 1);
                    const auto b = sampleFighterMotion(fighter, motion, frame, -1);
                    const float values[] = {
                        a.body_lean, a.body_bob, a.left_elbow.x, a.left_elbow.y,
                        a.left_hand.x, a.left_hand.y, a.right_elbow.x, a.right_elbow.y,
                        a.right_hand.x, a.right_hand.y, a.left_knee.x, a.left_knee.y,
                        a.left_foot.x, a.left_foot.y, a.right_knee.x, a.right_knee.y,
                        a.right_foot.x, a.right_foot.y,
                        b.body_lean, b.body_bob, b.left_elbow.x, b.left_elbow.y,
                        b.left_hand.x, b.left_hand.y, b.right_elbow.x, b.right_elbow.y,
                        b.right_hand.x, b.right_hand.y, b.left_knee.x, b.left_knee.y,
                        b.left_foot.x, b.left_foot.y, b.right_knee.x, b.right_knee.y,
                        b.right_foot.x, b.right_foot.y
                    };
                    for (const float value : values) {
                        require(std::isfinite(value), "motion frame contains a non-finite joint");
                        require(std::abs(value) <= 150.0F,
                                "motion frame joint exceeds the safe canvas envelope");
                    }
                    const auto repeated = sampleFighterMotion(fighter, motion, frame, 1);
                    require(repeated.right_hand.x == a.right_hand.x &&
                            repeated.left_foot.y == a.left_foot.y,
                            "motion sampling must be deterministic");
                }
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "All 29 fighter motion profiles and handed clips passed.\n";
    return EXIT_SUCCESS;
}
