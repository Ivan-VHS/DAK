#include "fighter_animation.hpp"

#include "procedural_combat.hpp"

#include <algorithm>
#include <utility>

namespace potreby {
namespace {
constexpr std::size_t clipIndex(AnimationClip clip) noexcept
{
    return static_cast<std::size_t>(clip);
}

constexpr std::array<std::size_t, clipIndex(AnimationClip::Count)> kRequiredFrames{{
    1, 6, 8, 8, 6, 4, 4, 4, 6, 6, 6, 4,
    3, 4, 5, 6, 7, 8, 9, 10, 8, 12, 4, 4,
    6, 6, 6, 6, 4, 4, 4
}};

AnimationClip comboClip(std::uint8_t combo_length) noexcept
{
    switch (combo_length) {
    case 3: return AnimationClip::Combo03;
    case 4: return AnimationClip::Combo04;
    case 5: return AnimationClip::Combo05;
    case 6: return AnimationClip::Combo06;
    case 7: return AnimationClip::Combo07;
    case 8: return AnimationClip::Combo08;
    case 9: return AnimationClip::Combo09;
    case 10: return AnimationClip::Combo10;
    default: return AnimationClip::PunchHand;
    }
}
} // namespace

AnimationCatalog::AnimationCatalog(std::size_t fighter_count) : fighters_(fighter_count)
{
    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        fighters_[index].id = "atlas_";
        if (index + 1 < 10) fighters_[index].id += "0";
        fighters_[index].id += std::to_string(index + 1);
    }
}

std::size_t AnimationCatalog::fighterCount() const noexcept { return fighters_.size(); }

const FighterAnimationSet* AnimationCatalog::fighter(std::size_t index) const noexcept
{
    return index < fighters_.size() ? &fighters_[index] : nullptr;
}

bool AnimationCatalog::hasClip(std::size_t fighter_index, AnimationClip clip) const noexcept
{
    if (fighter_index >= fighters_.size() || clip == AnimationClip::Count) return false;
    return !fighters_[fighter_index].clips[clipIndex(clip)].frames.empty();
}

bool AnimationCatalog::clipIsComplete(std::size_t fighter_index, AnimationClip clip) const noexcept
{
    if (!hasClip(fighter_index, clip)) return false;
    const auto& sequence = fighters_[fighter_index].clips[clipIndex(clip)];
    return sequence.frames.size() >= requiredFrameCount(clip);
}

bool AnimationCatalog::defineClip(std::size_t fighter_index, AnimationClip clip,
                                  std::vector<SpriteFrame> frames, bool loop,
                                  std::string* error)
{
    const auto fail = [error](std::string message) {
        if (error) *error = std::move(message);
        return false;
    };
    if (fighter_index >= fighters_.size()) return fail("fighter index is outside the catalog");
    if (clip == AnimationClip::Count) return fail("invalid animation clip");
    if (frames.empty()) return fail("animation clip must contain at least one frame");
    for (const auto& frame : frames) {
        if (frame.x < 0 || frame.y < 0 || frame.width <= 0 || frame.height <= 0)
            return fail("sprite frame has invalid source geometry");
        if (frame.duration_ticks == 0)
            return fail("sprite frame duration must be at least one tick");
    }
    auto& target = fighters_[fighter_index].clips[clipIndex(clip)];
    target.frames = std::move(frames);
    target.loop = loop;
    if (error) error->clear();
    return true;
}

void AnimationPlayer::bind(const AnimationCatalog& catalog, std::size_t fighter_index) noexcept
{
    catalog_ = &catalog;
    fighter_index_ = fighter_index;
    requested_clip_ = AnimationClip::ReadyPose;
    active_clip_ = AnimationClip::ReadyPose;
    frame_index_ = 0;
    frame_elapsed_ticks_ = 0;
    using_fallback_ = false;
    finished_ = false;
    (void)play(AnimationClip::ReadyPose, true);
}

bool AnimationPlayer::play(AnimationClip clip, bool restart_if_same) noexcept
{
    if (!catalog_ || clip == AnimationClip::Count || !catalog_->fighter(fighter_index_))
        return false;
    const bool same_request = requested_clip_ == clip;
    AnimationClip resolved = clip;
    using_fallback_ = false;
    if (!catalog_->hasClip(fighter_index_, resolved)) {
        resolved = AnimationClip::ReadyPose;
        using_fallback_ = resolved != clip;
    }
    if (!catalog_->hasClip(fighter_index_, resolved)) {
        requested_clip_ = clip;
        finished_ = true;
        return false;
    }
    if (!restart_if_same && same_request && active_clip_ == resolved && !finished_)
        return true;
    requested_clip_ = clip;
    active_clip_ = resolved;
    frame_index_ = 0;
    frame_elapsed_ticks_ = 0;
    finished_ = false;
    return true;
}

void AnimationPlayer::advance(std::uint32_t ticks) noexcept
{
    if (!catalog_ || ticks == 0 || finished_) return;
    const auto* set = catalog_->fighter(fighter_index_);
    if (!set) return;
    const auto& sequence = set->clips[clipIndex(active_clip_)];
    if (sequence.frames.empty()) {
        finished_ = true;
        return;
    }
    while (ticks > 0 && !finished_) {
        const auto duration = static_cast<std::uint32_t>(sequence.frames[frame_index_].duration_ticks);
        const auto remaining = duration > frame_elapsed_ticks_ ? duration - frame_elapsed_ticks_ : 0U;
        const auto consumed = std::min(ticks, remaining);
        frame_elapsed_ticks_ += consumed;
        ticks -= consumed;
        if (frame_elapsed_ticks_ < duration) break;
        frame_elapsed_ticks_ = 0;
        if (frame_index_ + 1 < sequence.frames.size()) ++frame_index_;
        else if (sequence.loop) frame_index_ = 0;
        else {
            frame_index_ = sequence.frames.size() - 1;
            finished_ = true;
        }
    }
}

bool AnimationPlayer::hasFrame() const noexcept { return currentFrame() != nullptr; }

const SpriteFrame* AnimationPlayer::currentFrame() const noexcept
{
    if (!catalog_) return nullptr;
    const auto* set = catalog_->fighter(fighter_index_);
    if (!set) return nullptr;
    const auto& sequence = set->clips[clipIndex(active_clip_)];
    if (sequence.frames.empty() || frame_index_ >= sequence.frames.size()) return nullptr;
    return &sequence.frames[frame_index_];
}

AnimationClip AnimationPlayer::requestedClip() const noexcept { return requested_clip_; }
AnimationClip AnimationPlayer::activeClip() const noexcept { return active_clip_; }
bool AnimationPlayer::usingFallback() const noexcept { return using_fallback_; }
bool AnimationPlayer::finished() const noexcept { return finished_; }
std::size_t AnimationPlayer::frameIndex() const noexcept { return frame_index_; }

bool AnimationPlayer::productionReady() const noexcept
{
    return catalog_ && !using_fallback_ && catalog_->clipIsComplete(fighter_index_, requested_clip_);
}

bool AnimationPlayer::shouldUseProceduralFallback() const noexcept
{
    return !productionReady();
}

std::string_view animationClipName(AnimationClip clip) noexcept
{
    constexpr std::array<std::string_view, clipIndex(AnimationClip::Count)> names{{
        "ready_pose", "idle", "walk", "run", "dash", "jump_start", "jump_flight", "jump_land",
        "backstep", "punch_hand", "kick_foot", "guard", "combo_03", "combo_04", "combo_05",
        "combo_06", "combo_07", "combo_08", "combo_09", "combo_10", "special", "ultimate",
        "hit_react", "combo_react", "fall", "defeat", "taunt", "mockery", "greeting", "reaction",
        "random_pose"
    }};
    const auto index = clipIndex(clip);
    return index < names.size() ? names[index] : std::string_view{"unknown"};
}

std::size_t requiredFrameCount(AnimationClip clip) noexcept
{
    const auto index = clipIndex(clip);
    return index < kRequiredFrames.size() ? kRequiredFrames[index] : 0;
}

SpriteFrame poseFrameForSlot(std::size_t slot) noexcept
{
    if (slot >= kFighterSpriteSlots) return {};
    return {
        static_cast<int>(slot % static_cast<std::size_t>(kSpriteAtlasColumns)) * kSpriteAtlasCellWidth,
        static_cast<int>(slot / static_cast<std::size_t>(kSpriteAtlasColumns)) * kSpriteAtlasCellHeight,
        kSpriteAtlasCellWidth, kSpriteAtlasCellHeight, 60
    };
}

AnimationClip clipForCombatMotion(CombatMotion motion, CombatAction action,
                                  std::uint8_t combo_length,
                                  bool special_move, bool ultimate_move) noexcept
{
    if (ultimate_move) return AnimationClip::Ultimate;
    if (special_move) return AnimationClip::Special;
    if (combo_length >= 3 && combo_length <= 10) return comboClip(combo_length);
    switch (motion) {
    case CombatMotion::Idle: return AnimationClip::Idle;
    case CombatMotion::Advancing: return AnimationClip::Walk;
    case CombatMotion::Retreating: return AnimationClip::Backstep;
    case CombatMotion::Jumping: return AnimationClip::JumpFlight;
    case CombatMotion::Attacking:
        return action == CombatAction::Foot ? AnimationClip::KickFoot : AnimationClip::PunchHand;
    case CombatMotion::Guarding: return AnimationClip::Guard;
    case CombatMotion::Hitstun: return AnimationClip::HitReact;
    case CombatMotion::Knockout: return AnimationClip::Defeat;
    }
    return AnimationClip::Idle;
}

AnimationCatalog makePoseOnlyCatalog(std::size_t fighter_count,
                                      std::size_t atlas_roster_offset)
{
    if (atlas_roster_offset > fighter_count ||
        kFighterSpriteSlots > fighter_count - atlas_roster_offset)
        return AnimationCatalog{};
    AnimationCatalog catalog(fighter_count);
    for (std::size_t slot = 0; slot < kFighterSpriteSlots; ++slot) {
        const std::size_t fighter_index = atlas_roster_offset + slot;
        if (!catalog.defineClip(fighter_index, AnimationClip::ReadyPose,
                                {poseFrameForSlot(slot)}, true))
            return AnimationCatalog{};
    }
    return catalog;
}

} // namespace potreby
