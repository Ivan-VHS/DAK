#include "potreby/replay.hpp"

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

std::string make_replay() {
    using namespace potreby;
    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);
    ReplayWriter writer(stream, ReplayHeader{});
    InputFrame raw{true, true, true, true};
    writer.append(ReplayFrame{1, raw, {}, 0x123456789abcdef0ULL});
    return stream.str();
}

void test_replay_round_trip_normalizes_inputs() {
    using namespace potreby;
    std::stringstream stream(make_replay(), std::ios::in | std::ios::binary);
    ReplayReader reader(stream);
    require(reader.header().tick_rate == kSimulationRateHz,
            "Replay reader must preserve the authoritative 60 Hz rate");
    ReplayFrame frame{};
    require(reader.read_next(frame), "Replay reader must return the recorded frame");
    require(frame.tick == 1, "Replay frame tick must be preserved");
    require(frame.player_one == InputFrame{false, false, false, true},
            "Replay inputs must be stored in canonical normalized form");
    require(frame.state_hash == 0x123456789abcdef0ULL,
            "Replay state hash must survive serialization");
    require(!reader.read_next(frame), "Replay reader must stop cleanly at end of file");
}

void test_writer_rejects_non_contiguous_ticks() {
    using namespace potreby;
    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);
    ReplayWriter writer(stream, ReplayHeader{});
    bool rejected = false;
    try {
        writer.append(ReplayFrame{2, {}, {}, 0});
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "Replay writer must reject a sequence that does not start at tick one");
}

void test_reader_rejects_truncated_frame() {
    using namespace potreby;
    std::string bytes = make_replay();
    require(!bytes.empty(), "Replay fixture must contain serialized data");
    bytes.pop_back();
    std::stringstream stream(bytes, std::ios::in | std::ios::binary);
    ReplayReader reader(stream);
    ReplayFrame frame{};
    bool rejected = false;
    try {
        (void)reader.read_next(frame);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "Replay reader must reject a truncated frame");
}

void test_writer_rejects_unknown_schema() {
    using namespace potreby;
    ReplayHeader header{};
    header.format_version = 99;
    std::stringstream stream(std::ios::in | std::ios::out | std::ios::binary);
    bool rejected = false;
    try {
        ReplayWriter writer(stream, header);
        (void)writer;
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "Replay writer must reject an unsupported format version");
}

} // namespace

int main() {
    try {
        test_replay_round_trip_normalizes_inputs();
        test_writer_rejects_non_contiguous_ticks();
        test_reader_rejects_truncated_frame();
        test_writer_rejects_unknown_schema();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby replay tests passed.\n";
    return 0;
}
