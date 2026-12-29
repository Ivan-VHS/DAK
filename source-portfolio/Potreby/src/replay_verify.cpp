#include "potreby/combat_simulation.hpp"
#include "potreby/replay.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    using namespace potreby;
    if (argc != 2) {
        std::cerr << "Usage: verify_replay <file.rply>\n";
        return 64;
    }

    try {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input) throw std::runtime_error("could not open replay file");
        ReplayReader reader(input);
        const ReplayHeader& header = reader.header();
        CombatSimulation simulation(
            {"Player 1", header.player_one_position, header.player_one_health,
             header.player_one_hurtbox},
            {"Player 2", header.player_two_position, header.player_two_health,
             header.player_two_hurtbox},
            header.move);

        ReplayFrame frame{};
        Tick verified_frames = 0;
        while (reader.read_next(frame)) {
            simulation.step(frame.player_one, frame.player_two);
            const std::uint64_t actual_hash = simulation.state_hash();
            if (actual_hash != frame.state_hash) {
                std::cerr << "Replay desync at tick " << frame.tick
                          << ": expected 0x" << std::hex << frame.state_hash
                          << ", got 0x" << actual_hash << '\n';
                return 1;
            }
            ++verified_frames;
        }
        if (verified_frames == 0) throw std::runtime_error("replay contains no frames");
        std::cout << "Replay verified: " << std::dec << verified_frames
                  << " frames; final state hash 0x" << std::hex
                  << simulation.state_hash() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Replay verification failed: " << error.what() << '\n';
        return 2;
    }
}
