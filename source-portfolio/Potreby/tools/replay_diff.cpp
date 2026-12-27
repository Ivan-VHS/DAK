#include "potreby/replay.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool same_header(const potreby::ReplayHeader& lhs, const potreby::ReplayHeader& rhs) {
    return lhs.format_version == rhs.format_version &&
           lhs.simulation_version == rhs.simulation_version &&
           lhs.tick_rate == rhs.tick_rate && lhs.prng_version == rhs.prng_version &&
           lhs.random_seed == rhs.random_seed &&
           lhs.player_one_position == rhs.player_one_position &&
           lhs.player_two_position == rhs.player_two_position &&
           lhs.player_one_hurtbox.width == rhs.player_one_hurtbox.width &&
           lhs.player_one_hurtbox.height == rhs.player_one_hurtbox.height &&
           lhs.player_two_hurtbox.width == rhs.player_two_hurtbox.width &&
           lhs.player_two_hurtbox.height == rhs.player_two_hurtbox.height &&
           lhs.player_one_health == rhs.player_one_health &&
           lhs.player_two_health == rhs.player_two_health &&
           lhs.move.startup_frames == rhs.move.startup_frames &&
           lhs.move.active_frames == rhs.move.active_frames &&
           lhs.move.recovery_frames == rhs.move.recovery_frames &&
           lhs.move.damage == rhs.move.damage &&
           lhs.move.hitstun_frames == rhs.move.hitstun_frames &&
           lhs.move.blockstun_frames == rhs.move.blockstun_frames &&
           lhs.move.range == rhs.move.range && lhs.move.pushback == rhs.move.pushback &&
           lhs.move.hitstop_frames == rhs.move.hitstop_frames &&
           lhs.move.hitbox.forward_offset == rhs.move.hitbox.forward_offset &&
           lhs.move.hitbox.vertical_offset == rhs.move.hitbox.vertical_offset &&
           lhs.move.hitbox.width == rhs.move.hitbox.width &&
           lhs.move.hitbox.height == rhs.move.hitbox.height &&
           lhs.move.hitbox.active_offset_frames == rhs.move.hitbox.active_offset_frames;
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: potreby_replay_diff <left.rply> <right.rply>\n";
        return 64;
    }

    try {
        std::ifstream left_file(argv[1], std::ios::binary);
        std::ifstream right_file(argv[2], std::ios::binary);
        if (!left_file || !right_file) throw std::runtime_error("could not open both replay files");
        potreby::ReplayReader left(left_file);
        potreby::ReplayReader right(right_file);
        if (!same_header(left.header(), right.header())) {
            std::cout << "Replay headers differ.\n";
            return 1;
        }

        potreby::ReplayFrame a{};
        potreby::ReplayFrame b{};
        std::uint64_t tick = 0;
        while (true) {
            const bool has_a = left.read_next(a);
            const bool has_b = right.read_next(b);
            if (has_a != has_b) {
                std::cout << "Replay length differs after tick " << tick << ".\n";
                return 1;
            }
            if (!has_a) break;
            ++tick;
            if (a != b) {
                std::cout << "First difference at tick " << tick << ": ";
                if (a.player_one != b.player_one || a.player_two != b.player_two) {
                    std::cout << "normalized input differs";
                } else {
                    std::cout << "state hash differs (0x" << std::hex << a.state_hash
                              << " vs 0x" << b.state_hash << ')';
                }
                std::cout << '\n';
                return 1;
            }
        }
        std::cout << "Replays match for " << tick << " ticks.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Replay diff failed: " << error.what() << '\n';
        return 2;
    }
}
