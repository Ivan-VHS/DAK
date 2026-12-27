#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace potreby::offline {

struct Profile {
    std::uint32_t wins = 0;
    std::uint32_t losses = 0;
    std::uint32_t matches_played = 0;
    std::uint8_t unlocked_stage = 1; // 1..10; 10 means the full route is clear.
    std::uint16_t completed_stages = 0; // low nine bits map to the nine arcade stages.
};

struct Replay {
    std::uint8_t player_one = 0;
    std::uint8_t player_two = 1;
    std::uint8_t arena = 0;
    std::uint8_t difficulty = 1;
    std::uint8_t mode = 0; // 0 arcade, 1 local versus, 2 training.
    bool player_one_won = false;
    std::uint16_t round_start_player_one_hp = 0;
    std::uint16_t round_start_player_two_hp = 0;
    std::uint16_t round_start_player_one_x = 360;
    std::uint16_t round_start_player_two_x = 920;
    std::uint8_t arena_damage_stage = 0;
    std::uint16_t player_one_hp = 0;
    std::uint16_t player_two_hp = 0;
    std::uint32_t seed = 0x50545242u;
    std::array<char, 10> player_one_inputs{};
    std::array<char, 10> player_two_inputs{};
};

inline std::uint64_t fnv1a64(const std::string& value) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char byte : value) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    return hash;
}

inline std::string checksum_suffix(const std::string& payload) {
    std::ostringstream out;
    out << "checksum=" << std::hex << fnv1a64(payload) << '\n';
    return out.str();
}

inline std::string checked_payload(const std::string& raw, const std::string& magic) {
    if (raw.rfind(magic + "\n", 0) != 0 && raw.rfind(magic + "\r\n", 0) != 0) {
        throw std::runtime_error("unsupported offline save format");
    }
    const auto marker = raw.rfind("checksum=");
    if (marker == std::string::npos || marker == 0) {
        throw std::runtime_error("offline save checksum is missing");
    }
    const std::string payload = raw.substr(0, marker);
    const std::string checksum_text = raw.substr(marker + 9);
    const auto delimiter = checksum_text.find_first_of("\r\n ");
    if (delimiter == std::string::npos ||
        (checksum_text.substr(delimiter) != "\n" && checksum_text.substr(delimiter) != "\r\n")) {
        throw std::runtime_error("offline save checksum trailer is malformed");
    }
    std::uint64_t stored = 0;
    const auto* first = checksum_text.data();
    const auto* last = first + delimiter;
    const auto parsed = std::from_chars(first, last, stored, 16);
    if (parsed.ec != std::errc{} || parsed.ptr != last || stored != fnv1a64(payload)) {
        throw std::runtime_error("offline save checksum mismatch");
    }
    return payload;
}

inline std::map<std::string, std::string> parse_fields(const std::string& payload,
                                                       const std::string& magic) {
    std::istringstream input(payload);
    std::string line;
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != magic) throw std::runtime_error("offline save header mismatch");

    std::map<std::string, std::string> fields;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto split = line.find('=');
        if (split == std::string::npos || split == 0 || split + 1 >= line.size()) {
            throw std::runtime_error("malformed offline save field");
        }
        const auto key = line.substr(0, split);
        if (!fields.emplace(key, line.substr(split + 1)).second) {
            throw std::runtime_error("duplicate offline save field");
        }
    }
    return fields;
}

inline std::uint32_t read_u32(const std::map<std::string, std::string>& fields,
                              const std::string& key) {
    const auto found = fields.find(key);
    if (found == fields.end()) throw std::runtime_error("missing offline save field: " + key);
    std::uint32_t value = 0;
    const auto* first = found->second.data();
    const auto* last = first + found->second.size();
    const auto parsed = std::from_chars(first, last, value);
    if (parsed.ec != std::errc{} || parsed.ptr != last) {
        throw std::runtime_error("invalid offline save integer: " + key);
    }
    return value;
}

inline std::string read_text(const std::map<std::string, std::string>& fields,
                             const std::string& key) {
    const auto found = fields.find(key);
    if (found == fields.end()) throw std::runtime_error("missing offline save field: " + key);
    return found->second;
}

inline std::string read_bounded_file(const std::filesystem::path& path,
                                     std::uintmax_t maximum_bytes) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) throw std::runtime_error("cannot inspect offline save: " + ec.message());
    if (size > maximum_bytes) throw std::runtime_error("offline save exceeds the size limit");
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot read offline save");
    std::string raw((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (raw.size() > maximum_bytes) throw std::runtime_error("offline save exceeds the size limit");
    return raw;
}

inline void atomic_write(const std::filesystem::path& path, const std::string& contents) {
    std::error_code ec;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) throw std::runtime_error("cannot create offline save directory: " + ec.message());
    }

    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("cannot create temporary offline save");
        output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        output.flush();
        if (!output) {
            output.close();
            std::filesystem::remove(temporary, ec);
            throw std::runtime_error("cannot flush temporary offline save");
        }
    }

    // On the supported Duck/Linux host, rename replaces an existing file atomically.
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        const auto rename_error = ec.message();
        std::error_code cleanup_error;
        std::filesystem::remove(temporary, cleanup_error);
        throw std::runtime_error("cannot commit offline save: " + rename_error);
    }
}

inline bool valid_profile(const Profile& profile) {
    constexpr std::uint32_t maximum_records = 100000000u;
    return profile.wins <= maximum_records && profile.losses <= maximum_records &&
           profile.matches_played <= maximum_records &&
           profile.unlocked_stage >= 1 && profile.unlocked_stage <= 10 &&
           (profile.completed_stages & 0xFE00u) == 0 &&
           profile.matches_played >= profile.wins &&
           profile.matches_played >= profile.losses &&
           profile.matches_played == profile.wins + profile.losses;
}

inline Profile load_profile(const std::filesystem::path& path) {
    std::error_code exists_error;
    if (!std::filesystem::exists(path, exists_error)) {
        if (exists_error) throw std::runtime_error("cannot inspect offline profile: " + exists_error.message());
        return {};
    }
    const std::string raw = read_bounded_file(path, 4096);

    // Migrate the original two-integer save without discarding the player's record.
    if (raw.rfind("POTREBY_PROFILE_V2\n", 0) != 0 &&
        raw.rfind("POTREBY_PROFILE_V2\r\n", 0) != 0) {
        std::istringstream legacy(raw);
        Profile migrated;
        if (!(legacy >> migrated.wins >> migrated.losses)) {
            throw std::runtime_error("unrecognized legacy profile");
        }
        std::string extra;
        if (legacy >> extra || migrated.wins > 100000000u || migrated.losses > 100000000u) {
            throw std::runtime_error("invalid legacy profile");
        }
        migrated.matches_played = migrated.wins + migrated.losses;
        if (!valid_profile(migrated)) throw std::runtime_error("legacy profile is out of range");
        return migrated;
    }

    const auto payload = checked_payload(raw, "POTREBY_PROFILE_V2");
    const auto fields = parse_fields(payload, "POTREBY_PROFILE_V2");
    Profile profile;
    profile.wins = read_u32(fields, "wins");
    profile.losses = read_u32(fields, "losses");
    profile.matches_played = read_u32(fields, "matches_played");
    const auto unlocked_stage = read_u32(fields, "unlocked_stage");
    const auto completed_stages = read_u32(fields, "completed_stages");
    if (unlocked_stage > 255 || completed_stages > 65535) {
        throw std::runtime_error("profile progression value is outside the supported range");
    }
    profile.unlocked_stage = static_cast<std::uint8_t>(unlocked_stage);
    profile.completed_stages = static_cast<std::uint16_t>(completed_stages);
    if (!valid_profile(profile)) throw std::runtime_error("profile values are outside the supported range");
    return profile;
}

inline void save_profile(const std::filesystem::path& path, const Profile& profile) {
    if (!valid_profile(profile)) throw std::runtime_error("refusing to save an invalid profile");
    std::ostringstream payload;
    payload << "POTREBY_PROFILE_V2\n"
            << "wins=" << profile.wins << '\n'
            << "losses=" << profile.losses << '\n'
            << "matches_played=" << profile.matches_played << '\n'
            << "unlocked_stage=" << static_cast<unsigned>(profile.unlocked_stage) << '\n'
            << "completed_stages=" << profile.completed_stages << '\n';
    const auto body = payload.str();
    atomic_write(path, body + checksum_suffix(body));
}

inline bool valid_inputs(const std::array<char, 10>& sequence) {
    unsigned fake_count = 0;
    for (const char value : sequence) {
        if (value != 'P' && value != 'K' && value != 'G' && value != 'F') return false;
        if (value == 'F') ++fake_count;
    }
    return fake_count <= 1;
}

inline bool valid_replay(const Replay& replay) {
    const auto maximum_health = [](std::uint8_t fighter) -> std::uint16_t {
        return fighter == 0 ? 1000 : 960;
    };
    return replay.player_one < 2 && replay.player_two < 2 &&
           replay.player_one != replay.player_two && replay.arena < 9 &&
           replay.difficulty < 3 && replay.mode < 3 &&
           replay.round_start_player_one_hp > 0 && replay.round_start_player_two_hp > 0 &&
           replay.round_start_player_one_hp <= maximum_health(replay.player_one) &&
           replay.round_start_player_two_hp <= maximum_health(replay.player_two) &&
           replay.round_start_player_one_x >= 160 && replay.round_start_player_one_x <= 1120 &&
           replay.round_start_player_two_x >= 160 && replay.round_start_player_two_x <= 1120 &&
           replay.round_start_player_one_x != replay.round_start_player_two_x &&
           replay.arena_damage_stage <= 3 &&
           replay.player_one_hp <= replay.round_start_player_one_hp &&
           replay.player_two_hp <= replay.round_start_player_two_hp &&
           replay.player_one_won == (replay.player_one_hp > replay.player_two_hp) &&
           valid_inputs(replay.player_one_inputs) && valid_inputs(replay.player_two_inputs);
}

inline std::string sequence_text(const std::array<char, 10>& sequence) {
    return std::string(sequence.begin(), sequence.end());
}

inline std::array<char, 10> read_sequence(const std::string& value, const std::string& key) {
    if (value.size() != 10) throw std::runtime_error("invalid replay sequence length: " + key);
    std::array<char, 10> sequence{};
    std::copy(value.begin(), value.end(), sequence.begin());
    if (!valid_inputs(sequence)) throw std::runtime_error("invalid replay input sequence: " + key);
    return sequence;
}

inline void save_replay(const std::filesystem::path& path, const Replay& replay) {
    if (!valid_replay(replay)) throw std::runtime_error("refusing to save an invalid replay");
    std::ostringstream payload;
    payload << "POTREBY_REPLAY_V3\n"
            << "player_one=" << static_cast<unsigned>(replay.player_one) << '\n'
            << "player_two=" << static_cast<unsigned>(replay.player_two) << '\n'
            << "arena=" << static_cast<unsigned>(replay.arena) << '\n'
            << "difficulty=" << static_cast<unsigned>(replay.difficulty) << '\n'
            << "mode=" << static_cast<unsigned>(replay.mode) << '\n'
            << "player_one_won=" << (replay.player_one_won ? 1 : 0) << '\n'
            << "round_start_player_one_hp=" << replay.round_start_player_one_hp << '\n'
            << "round_start_player_two_hp=" << replay.round_start_player_two_hp << '\n'
            << "round_start_player_one_x=" << replay.round_start_player_one_x << '\n'
            << "round_start_player_two_x=" << replay.round_start_player_two_x << '\n'
            << "arena_damage_stage=" << static_cast<unsigned>(replay.arena_damage_stage) << '\n'
            << "player_one_hp=" << replay.player_one_hp << '\n'
            << "player_two_hp=" << replay.player_two_hp << '\n'
            << "seed=" << replay.seed << '\n'
            << "player_one_inputs=" << sequence_text(replay.player_one_inputs) << '\n'
            << "player_two_inputs=" << sequence_text(replay.player_two_inputs) << '\n';
    const auto body = payload.str();
    atomic_write(path, body + checksum_suffix(body));
}

inline Replay load_replay(const std::filesystem::path& path) {
    std::error_code exists_error;
    if (!std::filesystem::exists(path, exists_error)) {
        if (exists_error) throw std::runtime_error("cannot inspect local replay: " + exists_error.message());
        throw std::runtime_error("no local replay is available");
    }
    const std::string raw = read_bounded_file(path, 4096);
    const auto payload = checked_payload(raw, "POTREBY_REPLAY_V3");
    const auto fields = parse_fields(payload, "POTREBY_REPLAY_V3");
    Replay replay;
    const auto player_one = read_u32(fields, "player_one");
    const auto player_two = read_u32(fields, "player_two");
    const auto arena = read_u32(fields, "arena");
    const auto difficulty = read_u32(fields, "difficulty");
    const auto mode = read_u32(fields, "mode");
    if (player_one > 255 || player_two > 255 || arena > 255 || difficulty > 255 || mode > 255) {
        throw std::runtime_error("replay selector value is outside the supported range");
    }
    replay.player_one = static_cast<std::uint8_t>(player_one);
    replay.player_two = static_cast<std::uint8_t>(player_two);
    replay.arena = static_cast<std::uint8_t>(arena);
    replay.difficulty = static_cast<std::uint8_t>(difficulty);
    replay.mode = static_cast<std::uint8_t>(mode);
    const auto winner = read_u32(fields, "player_one_won");
    if (winner > 1) throw std::runtime_error("invalid replay winner flag");
    replay.player_one_won = winner == 1;
    const auto round_start_player_one_hp = read_u32(fields, "round_start_player_one_hp");
    const auto round_start_player_two_hp = read_u32(fields, "round_start_player_two_hp");
    if (round_start_player_one_hp > 65535 || round_start_player_two_hp > 65535) {
        throw std::runtime_error("replay round-start health is outside the supported range");
    }
    replay.round_start_player_one_hp = static_cast<std::uint16_t>(round_start_player_one_hp);
    replay.round_start_player_two_hp = static_cast<std::uint16_t>(round_start_player_two_hp);
    const auto round_start_player_one_x = read_u32(fields, "round_start_player_one_x");
    const auto round_start_player_two_x = read_u32(fields, "round_start_player_two_x");
    const auto arena_damage_stage = read_u32(fields, "arena_damage_stage");
    if (round_start_player_one_x > 65535 || round_start_player_two_x > 65535 || arena_damage_stage > 255) {
        throw std::runtime_error("replay world state is outside the supported range");
    }
    replay.round_start_player_one_x = static_cast<std::uint16_t>(round_start_player_one_x);
    replay.round_start_player_two_x = static_cast<std::uint16_t>(round_start_player_two_x);
    replay.arena_damage_stage = static_cast<std::uint8_t>(arena_damage_stage);
    const auto player_one_hp = read_u32(fields, "player_one_hp");
    const auto player_two_hp = read_u32(fields, "player_two_hp");
    if (player_one_hp > 65535 || player_two_hp > 65535) {
        throw std::runtime_error("replay health value is outside the supported range");
    }
    replay.player_one_hp = static_cast<std::uint16_t>(player_one_hp);
    replay.player_two_hp = static_cast<std::uint16_t>(player_two_hp);
    replay.seed = read_u32(fields, "seed");
    replay.player_one_inputs = read_sequence(read_text(fields, "player_one_inputs"), "player_one_inputs");
    replay.player_two_inputs = read_sequence(read_text(fields, "player_two_inputs"), "player_two_inputs");
    if (!valid_replay(replay)) throw std::runtime_error("replay values are outside the supported range");
    return replay;
}

} // namespace potreby::offline
