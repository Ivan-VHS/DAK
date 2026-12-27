#include "potreby/combat_simulation.hpp"
#include "potreby/replay.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

int main(int argc, char** argv) {
    using namespace potreby;
    if (argc > 2) {
        std::cerr << "Usage: potreby_replay_smoke [output.rply]\n";
        return 64;
    }
    try {
        ReplayHeader header{};
        header.player_one_position = Position{400};
        header.player_two_position = Position{540};
        std::stringstream replay(std::ios::in | std::ios::out | std::ios::binary);
        CombatSimulation recording(
            {"Player 1", header.player_one_position, header.player_one_health, header.player_one_hurtbox},
            {"Player 2", header.player_two_position, header.player_two_health, header.player_two_hurtbox},
            header.move);
        ReplayWriter writer(replay, header);

        for (Tick tick = 1; tick <= 180; ++tick) {
            InputFrame one{};
            InputFrame two{};
            one.attack = (tick == 1 || tick == 70 || tick == 140);
            one.move_right = (tick >= 20 && tick < 30);
            two.block = (tick >= 2 && tick < 12);
            recording.step(one, two);
            writer.append(ReplayFrame{tick, normalize_input(one), normalize_input(two),
                                      recording.state_hash()});
        }

        if (argc == 2) {
            std::ofstream file(argv[1], std::ios::binary);
            if (!file) throw std::runtime_error("could not open replay output path");
            replay.seekg(0);
            file << replay.rdbuf();
            if (!file) throw std::runtime_error("could not write replay output file");
        }

        replay.clear();
        replay.seekg(0);
        ReplayReader reader(replay);
        const ReplayHeader& loaded = reader.header();
        CombatSimulation playback(
            {"Player 1", loaded.player_one_position, loaded.player_one_health, loaded.player_one_hurtbox},
            {"Player 2", loaded.player_two_position, loaded.player_two_health, loaded.player_two_hurtbox},
            loaded.move);

        ReplayFrame frame{};
        std::uint64_t count = 0;
        while (reader.read_next(frame)) {
            playback.step(frame.player_one, frame.player_two);
            if (playback.state_hash() != frame.state_hash) {
                std::cerr << "Replay mismatch at tick " << frame.tick << '\n';
                return 2;
            }
            ++count;
        }
        if (count != 180) throw std::runtime_error("replay smoke frame count mismatch");
        std::cout << "Replay smoke passed: " << count << " ticks, final state hash 0x"
                  << std::hex << playback.state_hash() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Replay smoke failed: " << error.what() << '\n';
        return 1;
    }
}
