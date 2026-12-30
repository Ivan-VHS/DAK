#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace potreby {

enum class CombatMotion : std::uint8_t;
enum class CombatAction : std::uint8_t;

inline constexpr std::size_t kFighterSpriteSlots = 15;
inline constexpr int kSpriteAtlasColumns = 5;
inline constexpr int kSpriteAtlasRows = 3;
inline constexpr int kSpriteAtlasCellWidth = 128;
inline constexpr int kSpriteAtlasCellHeight = 128;
inline constexpr int kSpriteAtlasWidth = kSpriteAtlasColumns * kSpriteAtlasCellWidth;
inline constexpr int kSpriteAtlasHeight = kSpriteAtlasRows * kSpriteAtlasCellHeight;

enum class AnimationClip : std::uint8_t {
    ReadyPose, Idle, Walk, Run, Dash, JumpStart, JumpFlight, JumpLand, Backstep,
    PunchHand, KickFoot, Guard,
    Combo03, Combo04, Combo05, Combo06, Combo07, Combo08, Combo09, Combo10,
    Special, Ultimate, HitReact, ComboReact, Fall, Defeat, Taunt, Mockery,
    Greeting, Reaction, RandomPose, Count
};

struct SpriteFrame {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    std::uint16_t duration_ticks = 1;
};

struct ClipSequence {
    std::vector<SpriteFrame> frames;
    bool loop = false;
};

struct FighterAnimationSet {
    std::string id;
    std::array<ClipSequence, static_cast<std::size_t>(AnimationClip::Count)> clips{};
};

class AnimationCatalog {
public:
    explicit AnimationCatalog(std::size_t fighter_count = kFighterSpriteSlots);
    [[nodiscard]] std::size_t fighterCount() const noexcept;
    [[nodiscard]] const FighterAnimationSet* fighter(std::size_t index) const noexcept;
    [[nodiscard]] bool hasClip(std::size_t fighter_index, AnimationClip clip) const noexcept;
    [[nodiscard]] bool clipIsComplete(std::size_t fighter_index, AnimationClip clip) const noexcept;
    [[nodiscard]] bool defineClip(std::size_t fighter_index, AnimationClip clip,
                                  std::vector<SpriteFrame> frames, bool loop,
                                  std::string* error = nullptr);
private:
    std::vector<FighterAnimationSet> fighters_;
};

class AnimationPlayer {
public:
    void bind(const AnimationCatalog& catalog, std::size_t fighter_index) noexcept;
    [[nodiscard]] bool play(AnimationClip clip, bool restart_if_same = false) noexcept;
    void advance(std::uint32_t ticks = 1) noexcept;
    [[nodiscard]] bool hasFrame() const noexcept;
    [[nodiscard]] const SpriteFrame* currentFrame() const noexcept;
    [[nodiscard]] AnimationClip requestedClip() const noexcept;
    [[nodiscard]] AnimationClip activeClip() const noexcept;
    [[nodiscard]] bool usingFallback() const noexcept;
    [[nodiscard]] bool finished() const noexcept;
    [[nodiscard]] bool productionReady() const noexcept;
    [[nodiscard]] bool shouldUseProceduralFallback() const noexcept;
    [[nodiscard]] std::size_t frameIndex() const noexcept;
private:
    const AnimationCatalog* catalog_ = nullptr;
    std::size_t fighter_index_ = 0;
    AnimationClip requested_clip_ = AnimationClip::ReadyPose;
    AnimationClip active_clip_ = AnimationClip::ReadyPose;
    std::size_t frame_index_ = 0;
    std::uint32_t frame_elapsed_ticks_ = 0;
    bool using_fallback_ = false;
    bool finished_ = false;
};

[[nodiscard]] std::string_view animationClipName(AnimationClip clip) noexcept;
[[nodiscard]] std::size_t requiredFrameCount(AnimationClip clip) noexcept;
[[nodiscard]] SpriteFrame poseFrameForSlot(std::size_t slot) noexcept;
[[nodiscard]] AnimationClip clipForCombatMotion(CombatMotion motion, CombatAction action,
                                                 std::uint8_t combo_length = 0,
                                                 bool special_move = false,
                                                 bool ultimate_move = false) noexcept;
[[nodiscard]] AnimationCatalog makePoseOnlyCatalog(
    std::size_t fighter_count = kFighterSpriteSlots,
    std::size_t atlas_roster_offset = 0);

} // namespace potreby
