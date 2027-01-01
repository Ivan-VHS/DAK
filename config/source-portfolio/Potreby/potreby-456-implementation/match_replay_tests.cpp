#include "match_replay.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

MatchReplay sample_replay()
{
    MatchReplay replay{};
    replay.game_version = "0.4.0";
    replay.fighter_one = 0;
    replay.fighter_two = 1;
    replay.arena = 4;
    replay.seed = 0x50545242u;
    replay.player_one_plan.fill(CombatAction::Hand);
    replay.player_one_plan[2] = CombatAction::Guard;
    replay.player_two_plan.fill(CombatAction::Foot);
    replay.ticks = 360;
    replay.state_hash = 0x0123456789abcdefULL;
    replay.winner = 0;
    return replay;
}

void test_round_trip_preserves_all_replay_fields()
{
    const auto path = std::filesystem::temp_directory_path() /
                      "potreby-match-replay-roundtrip.rply";
    std::string error;
    const auto source = sample_replay();
    require(write_match_replay(path, source, error), "Replay write failed: " + error);

    MatchReplay restored{};
    require(read_match_replay(path, restored, error), "Replay read failed: " + error);
    require(restored.game_version == source.game_version &&
            restored.fighter_one == source.fighter_one &&
            restored.fighter_two == source.fighter_two &&
            restored.arena == source.arena && restored.seed == source.seed &&
            restored.player_one_plan == source.player_one_plan &&
            restored.player_two_plan == source.player_two_plan &&
            restored.ticks == source.ticks && restored.state_hash == source.state_hash &&
            restored.winner == source.winner,
            "A replay round-trip must preserve the deterministic match contract");
    std::filesystem::remove(path);
}

void test_corrupt_headers_and_duplicate_fields_are_rejected()
{
    const auto path = std::filesystem::temp_directory_path() /
                      "potreby-match-replay-invalid.rply";
    {
        std::ofstream output(path, std::ios::trunc);
        output << "POTREBY_REPLAY_V1\n"
               << "game_version=0.4.0\n"
               << "fighter_one=0\n"
               << "fighter_one=1\n";
    }
    MatchReplay restored{};
    std::string error;
    require(!read_match_replay(path, restored, error),
            "Duplicate replay fields must be rejected");
    require(error.find("duplicate") != std::string::npos,
            "Duplicate-field failure should explain the malformed field");
    std::filesystem::remove(path);
}

void test_reader_accepts_windows_line_endings()
{
    const auto path = std::filesystem::temp_directory_path() /
                      "potreby-match-replay-crlf.rply";
    const auto source = sample_replay();
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output << "POTREBY_REPLAY_V1\r\n"
               << "game_version=" << source.game_version << "\r\n"
               << "fighter_one=" << source.fighter_one << "\r\n"
               << "fighter_two=" << source.fighter_two << "\r\n"
               << "arena=" << source.arena << "\r\n"
               << "seed=" << source.seed << "\r\n"
               << "plan_one=" << "PPGPPPPP" << "\r\n"
               << "plan_two=" << "KKKKKKKK" << "\r\n"
               << "ticks=" << source.ticks << "\r\n"
               << "state_hash=" << "0123456789abcdef" << "\r\n"
               << "winner=" << source.winner << "\r\n";
    }
    MatchReplay restored{};
    std::string error;
    require(read_match_replay(path, restored, error),
            "A Windows CRLF replay should load: " + error);
    require(restored.game_version == source.game_version &&
            restored.fighter_one == source.fighter_one &&
            restored.fighter_two == source.fighter_two &&
            restored.arena == source.arena && restored.seed == source.seed &&
            restored.ticks == source.ticks && restored.winner == source.winner &&
            restored.state_hash == 0x0123456789abcdefULL,
            "CRLF parsing must preserve replay metadata");
    std::filesystem::remove(path);
}

void test_replay_hash_binds_arena_roster_and_version_metadata()
{
    auto replay = sample_replay();
    const auto base_hash = calculate_match_replay_hash(0xabcdef0123456789ULL, replay);

    auto changed_arena = replay;
    changed_arena.arena = (replay.arena + 1u) % kMatchReplayArenaCount;
    require(calculate_match_replay_hash(0xabcdef0123456789ULL, changed_arena) != base_hash,
            "Changing the arena must change the replay fingerprint");

    auto changed_fighter = replay;
    changed_fighter.fighter_two = (replay.fighter_two + 1u) % kMatchReplayFighterCount;
    require(calculate_match_replay_hash(0xabcdef0123456789ULL, changed_fighter) != base_hash,
            "Changing a fighter ID must change the replay fingerprint");

    auto changed_version = replay;
    changed_version.game_version = "0.4.1";
    require(calculate_match_replay_hash(0xabcdef0123456789ULL, changed_version) != base_hash,
            "Changing the game version must change the replay fingerprint");
}

void test_invalid_plans_are_rejected_before_writing()
{
    auto replay = sample_replay();
    replay.player_one_plan[0] = static_cast<CombatAction>(255);
    std::string error;
    const auto path = std::filesystem::temp_directory_path() /
                      "potreby-match-replay-invalid-plan.rply";
    require(!write_match_replay(path, replay, error),
            "Unknown actions must never enter a persisted replay");
    require(!std::filesystem::exists(path),
            "A rejected replay must not leave a destination file");
}

void test_state_hash_is_stable_for_identical_fixed_tick_runs()
{
    ProceduralCombatConfig config{};
    config.player_one = {"One", 1000, 70, 86, 7, 100};
    config.player_two = {"Two", 1000, 65, 82, 7, 100};
    config.player_one_start_x = 360;
    config.player_two_start_x = 920;
    config.min_cell_seconds = 5;
    config.max_cell_seconds = 5;
    config.seed = 0x50545242u;
    ProceduralCombat::Plan plan{};
    plan.fill(CombatAction::Guard);

    ProceduralCombat first;
    ProceduralCombat second;
    first.start(config, plan, plan);
    second.start(config, plan, plan);
    first.step_ticks(120);
    second.step_ticks(120);
    require(first.state_hash() == second.state_hash(),
            "Identical seed, plans and fixed ticks must produce the same state hash");

    config.seed += 1u;
    ProceduralCombat different_seed;
    different_seed.start(config, plan, plan);
    different_seed.step_ticks(120);
    require(first.state_hash() != different_seed.state_hash(),
            "A different deterministic seed must be represented in the state hash");
}

} // namespace

int main()
{
    try {
        test_round_trip_preserves_all_replay_fields();
        test_corrupt_headers_and_duplicate_fields_are_rejected();
        test_reader_accepts_windows_line_endings();
        test_replay_hash_binds_arena_roster_and_version_metadata();
        test_invalid_plans_are_rejected_before_writing();
        test_state_hash_is_stable_for_identical_fixed_tick_runs();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby match-replay tests passed.\n";
    return 0;
}
