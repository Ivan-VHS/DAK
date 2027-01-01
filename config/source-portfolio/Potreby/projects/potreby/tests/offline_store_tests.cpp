#include "offline_store.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby::offline;

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

std::string read_all(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void write_all(const std::filesystem::path& path, const std::string& data) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << data;
}
}

int main() {
    namespace fs = std::filesystem;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("potreby-offline-tests-" + std::to_string(stamp));
    try {
        fs::create_directories(root);
        const auto profile_path = root / "profile.dat";
        const auto replay_path = root / "last_match.rpl";

        const auto empty = load_profile(profile_path);
        require(empty.wins == 0 && empty.losses == 0 && empty.unlocked_stage == 1,
                "missing profile must load safe defaults");

        Profile saved;
        saved.wins = 7;
        saved.losses = 3;
        saved.matches_played = 10;
        saved.unlocked_stage = 6;
        saved.completed_stages = 0b0000011111;
        save_profile(profile_path, saved);
        const auto loaded = load_profile(profile_path);
        require(loaded.wins == 7 && loaded.losses == 3 && loaded.matches_played == 10,
                "profile record must round-trip");
        saved.wins = 8;
        saved.matches_played = 11;
        save_profile(profile_path, saved);
        const auto replaced = load_profile(profile_path);
        require(replaced.wins == 8 && replaced.matches_played == 11,
                "atomic writer must safely replace an existing profile");
        saved.wins = 7;
        saved.matches_played = 10;
        save_profile(profile_path, saved);
        require(loaded.unlocked_stage == 6 && loaded.completed_stages == saved.completed_stages,
                "campaign progress must round-trip");
        require(!fs::exists(profile_path.string() + ".tmp"), "atomic writer must clean temporary files");

        const auto legacy_path = root / "legacy.dat";
        write_all(legacy_path, "12 5\n");
        const auto migrated = load_profile(legacy_path);
        require(migrated.wins == 12 && migrated.losses == 5 && migrated.matches_played == 17,
                "legacy profile must migrate without losing the old record");

        auto damaged_profile = read_all(profile_path);
        const auto wins_position = damaged_profile.find("wins=7");
        require(wins_position != std::string::npos, "test profile payload must include wins field");
        damaged_profile.replace(wins_position, 6, "wins=8");
        write_all(profile_path, damaged_profile);
        bool checksum_rejected = false;
        try { (void)load_profile(profile_path); } catch (const std::runtime_error&) { checksum_rejected = true; }
        require(checksum_rejected, "corrupted profile must fail checksum validation");

        Replay replay;
        replay.player_one = 0;
        replay.player_two = 1;
        replay.arena = 4;
        replay.difficulty = 2;
        replay.mode = 1;
        replay.player_one_won = true;
        replay.round_start_player_one_hp = 1000;
        replay.round_start_player_two_hp = 960;
        replay.round_start_player_one_x = 360;
        replay.round_start_player_two_x = 920;
        replay.arena_damage_stage = 1;
        replay.player_one_hp = 713;
        replay.player_two_hp = 0;
        replay.seed = 0x50545242u;
        replay.player_one_inputs = {'P','K','P','K','G','P','K','G','P','G'};
        replay.player_two_inputs = {'G','G','K','P','F','G','K','P','G','G'};
        save_replay(replay_path, replay);
        const auto playback = load_replay(replay_path);
        require(playback.player_one == replay.player_one && playback.player_two == replay.player_two,
                "replay fighter selection must round-trip");
        require(playback.arena == replay.arena && playback.difficulty == replay.difficulty &&
                playback.mode == replay.mode, "replay match settings must round-trip");
        require(playback.player_one_inputs == replay.player_one_inputs &&
                playback.player_two_inputs == replay.player_two_inputs,
                "replay must preserve both complete input streams");
        require(playback.player_one_won && playback.player_one_hp == 713 && playback.player_two_hp == 0,
                "replay result summary must round-trip");
        require(playback.round_start_player_one_hp == 1000 && playback.round_start_player_two_hp == 960,
                "replay must preserve exact round-start health for deterministic playback");
        require(playback.round_start_player_one_x == 360 && playback.round_start_player_two_x == 920 &&
                playback.arena_damage_stage == 1,
                "replay must preserve world positions and arena damage state");

        Replay invalid_health = replay;
        invalid_health.round_start_player_two_hp = 1000;
        require(!valid_replay(invalid_health), "replay must reject health above the selected fighter's maximum");
        Replay invalid_result = replay;
        invalid_result.player_one_won = false;
        require(!valid_replay(invalid_result), "replay must reject a winner flag inconsistent with final health");
        Replay invalid_position = replay;
        invalid_position.round_start_player_one_x = 120;
        require(!valid_replay(invalid_position), "replay must reject fighter positions outside the arena bounds");

        auto damaged_replay = read_all(replay_path);
        const auto arena_position = damaged_replay.find("arena=4");
        require(arena_position != std::string::npos, "test replay payload must include arena field");
        damaged_replay.replace(arena_position, 7, "arena=8");
        write_all(replay_path, damaged_replay);
        bool replay_checksum_rejected = false;
        try { (void)load_replay(replay_path); } catch (const std::runtime_error&) { replay_checksum_rejected = true; }
        require(replay_checksum_rejected, "corrupted replay must fail checksum validation");

        bool invalid_sequence_rejected = false;
        replay.player_one_inputs[0] = 'X';
        try { save_replay(replay_path, replay); } catch (const std::runtime_error&) { invalid_sequence_rejected = true; }
        require(invalid_sequence_rejected, "replay writer must reject unsupported input values");

        const auto oversized_path = root / "oversized.dat";
        write_all(oversized_path, std::string(4097, 'X'));
        bool oversized_rejected = false;
        try { (void)load_profile(oversized_path); } catch (const std::runtime_error&) { oversized_rejected = true; }
        require(oversized_rejected, "oversized local save must be rejected before parsing");

        const auto narrow_profile_path = root / "narrow-profile.dat";
        std::string narrow_payload = "POTREBY_PROFILE_V2\n"
            "wins=1\nlosses=0\nmatches_played=1\nunlocked_stage=257\ncompleted_stages=0\n";
        write_all(narrow_profile_path, narrow_payload + checksum_suffix(narrow_payload));
        bool narrowing_rejected = false;
        try { (void)load_profile(narrow_profile_path); } catch (const std::runtime_error&) { narrowing_rejected = true; }
        require(narrowing_rejected, "profile progression must reject integer overflow instead of truncating");

        const auto bad_trailer_path = root / "bad-trailer.dat";
        write_all(bad_trailer_path, read_all(narrow_profile_path) + "injected\n");
        bool trailer_rejected = false;
        try { (void)load_profile(bad_trailer_path); } catch (const std::runtime_error&) { trailer_rejected = true; }
        require(trailer_rejected, "extra bytes after checksum must be rejected");

        const auto crlf_profile_path = root / "crlf-profile.dat";
        std::string crlf_payload = "POTREBY_PROFILE_V2\r\nwins=2\r\nlosses=1\r\nmatches_played=3\r\nunlocked_stage=2\r\ncompleted_stages=1\r\n";
        std::string crlf_file = crlf_payload + checksum_suffix(crlf_payload);
        const auto checksum_end = crlf_file.rfind('\n');
        crlf_file.insert(checksum_end, "\r");
        write_all(crlf_profile_path, crlf_file);
        const auto crlf_loaded = load_profile(crlf_profile_path);
        require(crlf_loaded.wins == 2 && crlf_loaded.losses == 1 && crlf_loaded.unlocked_stage == 2,
                "profile reader must accept a valid Windows CRLF save");

        fs::remove_all(root);
        std::cout << "POTREBY OFFLINE STORE TESTS: PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "POTREBY OFFLINE STORE TESTS: FAIL: " << error.what() << '\n';
        std::error_code ec;
        fs::remove_all(root, ec);
        return 1;
    }
}
