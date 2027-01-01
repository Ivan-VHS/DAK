#include "match_replay.hpp"

#include <charconv>
#include <fstream>
#include <iomanip>
#include <map>
#include <system_error>
#include <utility>

namespace potreby {
namespace {
constexpr const char* kReplayHeader = "POTREBY_REPLAY_V1";
constexpr std::uint32_t kMaximumReplayTicks =
    static_cast<std::uint32_t>(kCombatCellCount) * 15u *
    static_cast<std::uint32_t>(kCombatTicksPerSecond);

bool valid_version(const std::string& value) noexcept
{
    if (value.empty() || value.size() > 32) return false;
    for (const unsigned char character : value) {
        const bool accepted = (character >= '0' && character <= '9') ||
                              (character >= 'a' && character <= 'z') ||
                              (character >= 'A' && character <= 'Z') ||
                              character == '.' || character == '-' || character == '+';
        if (!accepted) return false;
    }
    return true;
}

bool valid_plan(const ProceduralCombat::Plan& plan) noexcept
{
    for (const auto action : plan) {
        if (action != CombatAction::Hand && action != CombatAction::Foot &&
            action != CombatAction::Guard) return false;
    }
    return true;
}

std::string encode_plan(const ProceduralCombat::Plan& plan)
{
    std::string result;
    result.reserve(kCombatCellCount);
    for (const auto action : plan) result.push_back(ProceduralCombat::action_code(action));
    return result;
}

bool decode_plan(const std::string& value, ProceduralCombat::Plan& plan) noexcept
{
    if (value.size() != kCombatCellCount) return false;
    for (std::size_t index = 0; index < kCombatCellCount; ++index) {
        switch (value[index]) {
        case 'P': plan[index] = CombatAction::Hand; break;
        case 'K': plan[index] = CombatAction::Foot; break;
        case 'G': plan[index] = CombatAction::Guard; break;
        default: return false;
        }
    }
    return true;
}

template <typename Integer>
bool parse_integer(const std::string& value, Integer& result, int base = 10) noexcept
{
    if (value.empty()) return false;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result, base);
    return parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size();
}

bool valid_replay(const MatchReplay& replay, std::string& error)
{
    if (!valid_version(replay.game_version)) {
        error = "invalid game_version";
        return false;
    }
    if (replay.fighter_one >= kMatchReplayFighterCount ||
        replay.fighter_two >= kMatchReplayFighterCount) {
        error = "fighter identifiers are outside the v1 roster contract";
        return false;
    }
    if (replay.arena >= kMatchReplayArenaCount) {
        error = "arena identifier is outside the v1 arena contract";
        return false;
    }
    if (!valid_plan(replay.player_one_plan) || !valid_plan(replay.player_two_plan)) {
        error = "a plan contains an unsupported action";
        return false;
    }
    if (replay.ticks == 0 || replay.ticks > kMaximumReplayTicks) {
        error = "simulation tick count is outside the supported replay window";
        return false;
    }
    if (replay.winner < -1 || replay.winner > 1) {
        error = "winner must be -1 (draw), 0 or 1";
        return false;
    }
    return true;
}
} // namespace

std::uint64_t calculate_match_replay_hash(std::uint64_t combat_state_hash,
                                          const MatchReplay& replay) noexcept
{
    // FNV-1a binds the engine snapshot to every field that selects the match context.
    std::uint64_t hash = 14695981039346656037ULL;
    const auto append_byte = [&hash](std::uint8_t value) noexcept {
        hash ^= value;
        hash *= 1099511628211ULL;
    };
    const auto append_u32 = [&append_byte](std::uint32_t value) noexcept {
        for (unsigned shift = 0; shift < 32; shift += 8) {
            append_byte(static_cast<std::uint8_t>((value >> shift) & 0xffu));
        }
    };
    const auto append_u64 = [&append_byte](std::uint64_t value) noexcept {
        for (unsigned shift = 0; shift < 64; shift += 8) {
            append_byte(static_cast<std::uint8_t>((value >> shift) & 0xffu));
        }
    };
    const auto append_text = [&append_byte, &append_u32](const std::string& value) noexcept {
        append_u32(static_cast<std::uint32_t>(value.size()));
        for (const unsigned char character : value) append_byte(character);
    };

    append_u32(kMatchReplaySchemaVersion);
    append_u64(combat_state_hash);
    append_text(replay.game_version);
    append_u32(replay.fighter_one);
    append_u32(replay.fighter_two);
    append_u32(replay.arena);
    append_u32(replay.seed);
    for (const auto action : replay.player_one_plan) {
        append_byte(static_cast<std::uint8_t>(action));
    }
    for (const auto action : replay.player_two_plan) {
        append_byte(static_cast<std::uint8_t>(action));
    }
    append_u32(replay.ticks);
    append_u32(static_cast<std::uint32_t>(replay.winner));
    return hash;
}

bool write_match_replay(const std::filesystem::path& path,
                        const MatchReplay& replay,
                        std::string& error)
{
    error.clear();
    if (!valid_replay(replay, error)) return false;

    std::error_code filesystem_error;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), filesystem_error);
        if (filesystem_error) {
            error = "cannot create replay directory: " + filesystem_error.message();
            return false;
        }
    }

    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            error = "cannot open temporary replay file";
            return false;
        }
        output << kReplayHeader << '\n'
               << "game_version=" << replay.game_version << '\n'
               << "fighter_one=" << replay.fighter_one << '\n'
               << "fighter_two=" << replay.fighter_two << '\n'
               << "arena=" << replay.arena << '\n'
               << "seed=" << replay.seed << '\n'
               << "plan_one=" << encode_plan(replay.player_one_plan) << '\n'
               << "plan_two=" << encode_plan(replay.player_two_plan) << '\n'
               << "ticks=" << replay.ticks << '\n'
               << "state_hash=" << std::hex << std::setw(16) << std::setfill('0')
               << replay.state_hash << std::dec << '\n'
               << "winner=" << replay.winner << '\n';
        output.close();
        if (!output) {
            std::filesystem::remove(temporary, filesystem_error);
            error = "failed while writing replay data";
            return false;
        }
    }

    std::filesystem::rename(temporary, path, filesystem_error);
    if (filesystem_error) {
        const std::string rename_message = filesystem_error.message();
        std::error_code cleanup_error;
        std::filesystem::remove(temporary, cleanup_error);
        error = "cannot commit replay file: " + rename_message;
        return false;
    }
    return true;
}

bool read_match_replay(const std::filesystem::path& path,
                       MatchReplay& replay,
                       std::string& error)
{
    error.clear();
    std::error_code size_error;
    const auto file_size = std::filesystem::file_size(path, size_error);
    if (size_error) {
        error = "cannot inspect replay file size: " + size_error.message();
        return false;
    }
    constexpr std::uintmax_t kMaximumReplayFileBytes = 4096;
    if (file_size > kMaximumReplayFileBytes) {
        error = "replay file exceeds the 4 KiB v1 input limit";
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "cannot open replay file";
        return false;
    }

    std::string header;
    if (!std::getline(input, header)) {
        error = "unsupported or corrupt replay header";
        return false;
    }
    if (!header.empty() && header.back() == '\r') header.pop_back();
    if (header != kReplayHeader) {
        error = "unsupported or corrupt replay header";
        return false;
    }

    std::map<std::string, std::string> fields;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto separator = line.find('=');
        if (separator == std::string::npos || separator == 0 ||
            separator + 1 >= line.size()) {
            error = "malformed replay field";
            return false;
        }
        const auto inserted = fields.emplace(line.substr(0, separator),
                                             line.substr(separator + 1));
        if (!inserted.second) {
            error = "duplicate replay field: " + inserted.first->first;
            return false;
        }
    }
    if (input.bad()) {
        error = "failed while reading replay file";
        return false;
    }

    static constexpr const char* required_fields[] = {
        "game_version", "fighter_one", "fighter_two", "arena", "seed",
        "plan_one", "plan_two", "ticks", "state_hash", "winner"
    };
    if (fields.size() != sizeof(required_fields) / sizeof(required_fields[0])) {
        error = "replay field count does not match v1 schema";
        return false;
    }
    for (const char* key : required_fields) {
        if (fields.find(key) == fields.end()) {
            error = std::string("missing replay field: ") + key;
            return false;
        }
    }

    MatchReplay candidate{};
    candidate.game_version = fields.at("game_version");
    std::uint64_t state_hash = 0;
    if (!parse_integer(fields.at("fighter_one"), candidate.fighter_one) ||
        !parse_integer(fields.at("fighter_two"), candidate.fighter_two) ||
        !parse_integer(fields.at("arena"), candidate.arena) ||
        !parse_integer(fields.at("seed"), candidate.seed) ||
        !decode_plan(fields.at("plan_one"), candidate.player_one_plan) ||
        !decode_plan(fields.at("plan_two"), candidate.player_two_plan) ||
        !parse_integer(fields.at("ticks"), candidate.ticks) ||
        !parse_integer(fields.at("state_hash"), state_hash, 16) ||
        !parse_integer(fields.at("winner"), candidate.winner)) {
        error = "one or more replay fields have invalid values";
        return false;
    }
    candidate.state_hash = state_hash;
    if (!valid_replay(candidate, error)) return false;

    replay = std::move(candidate);
    return true;
}

} // namespace potreby
