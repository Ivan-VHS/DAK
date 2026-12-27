#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace potreby {

inline constexpr std::uint32_t kMatchReplaySchemaVersion = 1;
inline constexpr std::uint32_t kMatchReplayFighterCount = 14;
inline constexpr std::uint32_t kMatchReplayArenaCount = 9;

struct MatchReplay {
    std::string game_version;
    std::uint32_t fighter_one = 0;
    std::uint32_t fighter_two = 1;
    std::uint32_t arena = 0;
    std::uint32_t seed = 0;
    ProceduralCombat::Plan player_one_plan{};
    ProceduralCombat::Plan player_two_plan{};
    std::uint32_t ticks = 0;
    std::uint64_t state_hash = 0;
    int winner = -1;
};

[[nodiscard]] bool write_match_replay(const std::filesystem::path& path,
                                      const MatchReplay& replay,
                                      std::string& error);
[[nodiscard]] bool read_match_replay(const std::filesystem::path& path,
                                     MatchReplay& replay,
                                     std::string& error);

// Binds the engine snapshot to the replay's version, roster, arena and input metadata.
[[nodiscard]] std::uint64_t calculate_match_replay_hash(
    std::uint64_t combat_state_hash,
    const MatchReplay& replay) noexcept;

} // namespace potreby
