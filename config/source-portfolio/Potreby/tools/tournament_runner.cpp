#include "potreby/combat_simulation.hpp"
#include "potreby/runtime.hpp"

#include <charconv>
#include <cstdint>
#include <iostream>
#include <string_view>

namespace {

template <typename T>
bool parse_integer(std::string_view text, T& value) {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

potreby::InputFrame choose_cpu_input(const potreby::FighterView& self,
                                     const potreby::FighterView& opponent,
                                     potreby::DeterministicRng& rng) {
    const std::int64_t delta = static_cast<std::int64_t>(opponent.position.raw()) -
                               static_cast<std::int64_t>(self.position.raw());
    const std::int64_t distance = delta < 0 ? -delta : delta;
    const std::uint32_t roll = rng.next_u32() % 100U;

    if (distance > potreby::Position{150}.raw()) {
        return {delta < 0, delta > 0, false, false};
    }
    if (roll < 46U) return {false, false, true, false};
    if (roll < 72U) return {false, false, false, true};
    if (roll < 86U) return {delta > 0, delta < 0, false, false};
    return {};
}

} // namespace

int main(int argc, char** argv) {
    using namespace potreby;
    std::uint64_t matches = 10000;
    std::uint64_t seed = 0x5054524259544f55ULL;
    Tick max_ticks = 1800;

    for (int index = 1; index < argc; ++index) {
        const std::string_view option(argv[index]);
        if (index + 1 >= argc) {
            std::cerr << "Missing value for " << option << '\n';
            return 64;
        }
        const std::string_view value(argv[++index]);
        bool valid = false;
        if (option == "--matches") valid = parse_integer(value, matches);
        else if (option == "--seed") valid = parse_integer(value, seed);
        else if (option == "--max-ticks") valid = parse_integer(value, max_ticks);
        else {
            std::cerr << "Unknown option: " << option << '\n';
            return 64;
        }
        if (!valid) {
            std::cerr << "Invalid integer for " << option << '\n';
            return 64;
        }
    }

    if (matches == 0 || matches > 1000000 || max_ticks == 0 || max_ticks > 10000000) {
        std::cerr << "Matches must be 1..1000000 and max ticks 1..10000000.\n";
        return 64;
    }

    std::uint64_t player_one_wins = 0;
    std::uint64_t player_two_wins = 0;
    std::uint64_t draws = 0;
    std::uint64_t total_ticks = 0;

    for (std::uint64_t match_index = 0; match_index < matches; ++match_index) {
        const std::uint64_t match_seed = seed + match_index * 0x9e3779b97f4a7c15ULL;
        DeterministicRng p1_rng(match_seed ^ 0x243f6a8885a308d3ULL);
        DeterministicRng p2_rng(match_seed ^ 0x13198a2e03707344ULL);
        CombatSimulation match({"P1", Position{250}, 1000, {}},
                               {"P2", Position{750}, 1000, {}});

        Tick ticks = 0;
        for (; ticks < max_ticks && !match.round_over(); ++ticks) {
            const FighterView one = match.player_one();
            const FighterView two = match.player_two();
            match.step(choose_cpu_input(one, two, p1_rng),
                       choose_cpu_input(two, one, p2_rng));
        }
        total_ticks += ticks;
        if (match.player_one().health > 0 && match.player_two().health == 0) {
            ++player_one_wins;
        } else if (match.player_two().health > 0 && match.player_one().health == 0) {
            ++player_two_wins;
        } else {
            ++draws;
        }
    }

    const double mean_ticks = static_cast<double>(total_ticks) /
                              static_cast<double>(matches);
    std::cout << "matches=" << matches
              << " p1_wins=" << player_one_wins
              << " p2_wins=" << player_two_wins
              << " draws=" << draws
              << " mean_ticks=" << mean_ticks
              << " seed=" << seed << '\n';
    return 0;
}
