#include "potreby/replay.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {

void write_input(std::ostream& output, const potreby::InputFrame& input) {
    output << "{\"left\":" << (input.move_left ? "true" : "false")
           << ",\"right\":" << (input.move_right ? "true" : "false")
           << ",\"attack\":" << (input.attack ? "true" : "false")
           << ",\"block\":" << (input.block ? "true" : "false") << '}';
}

} // namespace

int main(int argc, char** argv) {
    using namespace potreby;
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: potreby_replay_to_json <input.rply> [output.json]\n";
        return 64;
    }

    try {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input) throw std::runtime_error("could not open replay file");
        ReplayReader reader(input);

        std::ofstream file;
        std::ostream* output = &std::cout;
        if (argc == 3) {
            file.open(argv[2], std::ios::binary);
            if (!file) throw std::runtime_error("could not open JSON output path");
            output = &file;
        }

        const ReplayHeader& header = reader.header();
        *output << "{\n"
                << "  \"schema_version\": 1,\n"
                << "  \"format_version\": " << header.format_version << ",\n"
                << "  \"simulation_version\": " << header.simulation_version << ",\n"
                << "  \"tick_rate\": " << header.tick_rate << ",\n"
                << "  \"prng_version\": " << header.prng_version << ",\n"
                << "  \"random_seed\": \"0x" << std::hex << header.random_seed
                << std::dec << "\",\n"
                << "  \"frames\": [\n";

        ReplayFrame frame{};
        Tick count = 0;
        while (reader.read_next(frame)) {
            if (count != 0) *output << ",\n";
            *output << "    {\"tick\":" << frame.tick << ",\"p1\":";
            write_input(*output, frame.player_one);
            *output << ",\"p2\":";
            write_input(*output, frame.player_two);
            *output << ",\"state_hash\":\"0x" << std::hex << frame.state_hash
                    << std::dec << "\"}";
            ++count;
        }

        *output << "\n  ],\n  \"frame_count\": " << count << "\n}\n";
        if (!*output) throw std::runtime_error("failed while writing JSON replay");
        if (count == 0) throw std::runtime_error("replay contains no frames");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Replay JSON export failed: " << error.what() << '\n';
        return 2;
    }
}
