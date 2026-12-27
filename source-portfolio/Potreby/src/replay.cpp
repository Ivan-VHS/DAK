#include "potreby/replay.hpp"

#include <array>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <type_traits>

namespace potreby {
namespace {

void write_bytes(std::ostream& output, const char* data, std::streamsize size) {
    output.write(data, size);
    if (!output) throw std::runtime_error("failed to write replay data");
}

void read_bytes(std::istream& input, char* data, std::streamsize size) {
    input.read(data, size);
    if (input.gcount() != size) throw std::runtime_error("truncated replay file");
}

template <typename T>
void write_le(std::ostream& output, T value) {
    using Unsigned = std::make_unsigned_t<T>;
    Unsigned bits = static_cast<Unsigned>(value);
    std::array<char, sizeof(T)> bytes{};
    for (std::size_t index = 0; index < sizeof(T); ++index) {
        bytes[index] = static_cast<char>(bits & 0xffU);
        bits >>= 8U;
    }
    write_bytes(output, bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

template <typename T>
T read_le(std::istream& input) {
    using Unsigned = std::make_unsigned_t<T>;
    std::array<char, sizeof(T)> bytes{};
    read_bytes(input, bytes.data(), static_cast<std::streamsize>(bytes.size()));
    std::uint64_t value = 0;
    for (std::size_t index = 0; index < sizeof(T); ++index) {
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(bytes[index])) << (index * 8U);
    }
    return static_cast<T>(static_cast<Unsigned>(value));
}

void write_header(std::ostream& output, const ReplayHeader& header) {
    constexpr std::array<char, 4> magic{'R', 'P', 'L', 'Y'};
    write_bytes(output, magic.data(), 4);
    write_le(output, header.format_version);
    write_le(output, header.simulation_version);
    write_le(output, header.tick_rate);
    write_le(output, header.prng_version);
    write_le(output, header.random_seed);
    write_le(output, header.player_one_position.raw());
    write_le(output, header.player_two_position.raw());
    write_le(output, header.player_one_hurtbox.width.raw());
    write_le(output, header.player_one_hurtbox.height.raw());
    write_le(output, header.player_two_hurtbox.width.raw());
    write_le(output, header.player_two_hurtbox.height.raw());
    write_le(output, header.player_one_health);
    write_le(output, header.player_two_health);
    write_le(output, header.move.startup_frames);
    write_le(output, header.move.active_frames);
    write_le(output, header.move.recovery_frames);
    write_le(output, header.move.damage);
    write_le(output, header.move.hitstun_frames);
    write_le(output, header.move.blockstun_frames);
    write_le(output, header.move.range.raw());
    write_le(output, header.move.pushback.raw());
    write_le(output, header.move.hitstop_frames);
    write_le(output, header.move.hitbox.forward_offset.raw());
    write_le(output, header.move.hitbox.vertical_offset.raw());
    write_le(output, header.move.hitbox.width.raw());
    write_le(output, header.move.hitbox.height.raw());
    write_le(output, header.move.hitbox.active_offset_frames);
}

ReplayHeader read_header(std::istream& input) {
    std::array<char, 4> magic{};
    read_bytes(input, magic.data(), 4);
    if (magic != std::array<char, 4>{'R', 'P', 'L', 'Y'}) {
        throw std::runtime_error("invalid replay magic; expected RPLY");
    }

    ReplayHeader header{};
    header.format_version = read_le<std::uint16_t>(input);
    header.simulation_version = read_le<std::uint16_t>(input);
    header.tick_rate = read_le<std::uint32_t>(input);
    header.prng_version = read_le<std::uint32_t>(input);
    header.random_seed = read_le<std::uint64_t>(input);
    header.player_one_position = Position::from_raw(read_le<std::int32_t>(input));
    header.player_two_position = Position::from_raw(read_le<std::int32_t>(input));
    header.player_one_hurtbox.width = Position::from_raw(read_le<std::int32_t>(input));
    header.player_one_hurtbox.height = Position::from_raw(read_le<std::int32_t>(input));
    header.player_two_hurtbox.width = Position::from_raw(read_le<std::int32_t>(input));
    header.player_two_hurtbox.height = Position::from_raw(read_le<std::int32_t>(input));
    header.player_one_health = read_le<std::int32_t>(input);
    header.player_two_health = read_le<std::int32_t>(input);
    header.move.startup_frames = read_le<Frame>(input);
    header.move.active_frames = read_le<Frame>(input);
    header.move.recovery_frames = read_le<Frame>(input);
    header.move.damage = read_le<std::int32_t>(input);
    header.move.hitstun_frames = read_le<Frame>(input);
    header.move.blockstun_frames = read_le<Frame>(input);
    header.move.range = Position::from_raw(read_le<std::int32_t>(input));
    header.move.pushback = Position::from_raw(read_le<std::int32_t>(input));
    header.move.hitstop_frames = read_le<Frame>(input);
    header.move.hitbox.forward_offset = Position::from_raw(read_le<std::int32_t>(input));
    header.move.hitbox.vertical_offset = Position::from_raw(read_le<std::int32_t>(input));
    header.move.hitbox.width = Position::from_raw(read_le<std::int32_t>(input));
    header.move.hitbox.height = Position::from_raw(read_le<std::int32_t>(input));
    header.move.hitbox.active_offset_frames = read_le<Frame>(input);

    if (header.format_version != kReplayFormatVersion) {
        throw std::runtime_error("unsupported .rply format version");
    }
    if (header.simulation_version != kSimulationVersion) {
        throw std::runtime_error("unsupported simulation version in replay");
    }
    if (header.tick_rate != kSimulationRateHz) {
        throw std::runtime_error("replay tick rate does not match 60 Hz contract");
    }
    if (header.prng_version != kPrngAlgorithmVersion) {
        throw std::runtime_error("unsupported replay PRNG algorithm version");
    }
    if (header.player_one_health <= 0 || header.player_two_health <= 0 ||
        header.player_one_hurtbox.width <= Position{0} ||
        header.player_one_hurtbox.height <= Position{0} ||
        header.player_two_hurtbox.width <= Position{0} ||
        header.player_two_hurtbox.height <= Position{0}) {
        throw std::runtime_error("replay header contains invalid fighter configuration");
    }
    const Moveset replay_moveset{1U, {{"replay_move", header.move}}};
    if (!validate_moveset(replay_moveset).empty()) {
        throw std::runtime_error("replay header contains invalid move data");
    }
    return header;
}

std::uint8_t pack_input(const InputFrame& raw) {
    const InputFrame input = normalize_input(raw);
    return static_cast<std::uint8_t>((input.move_left ? 1U : 0U) |
                                     (input.move_right ? 2U : 0U) |
                                     (input.attack ? 4U : 0U) |
                                     (input.block ? 8U : 0U));
}

InputFrame unpack_input(std::uint8_t bits) {
    if ((bits & 0xf0U) != 0U) throw std::runtime_error("replay input contains unknown flags");
    InputFrame input{
        (bits & 1U) != 0U,
        (bits & 2U) != 0U,
        (bits & 4U) != 0U,
        (bits & 8U) != 0U
    };
    if (normalize_input(input) != input) {
        throw std::runtime_error("replay input frame is not normalized");
    }
    return input;
}

} // namespace

ReplayWriter::ReplayWriter(std::ostream& output, const ReplayHeader& header)
    : output_(output) {
    if (header.format_version != kReplayFormatVersion ||
        header.simulation_version != kSimulationVersion ||
        header.tick_rate != kSimulationRateHz ||
        header.prng_version != kPrngAlgorithmVersion) {
        throw std::invalid_argument("replay header version fields are not supported");
    }
    if (header.player_one_health <= 0 || header.player_two_health <= 0 ||
        header.player_one_hurtbox.width <= Position{0} ||
        header.player_one_hurtbox.height <= Position{0} ||
        header.player_two_hurtbox.width <= Position{0} ||
        header.player_two_hurtbox.height <= Position{0}) {
        throw std::invalid_argument("replay fighter configuration must be positive");
    }
    const Moveset replay_moveset{1U, {{"replay_move", header.move}}};
    if (!validate_moveset(replay_moveset).empty()) {
        throw std::invalid_argument("replay move data is invalid");
    }
    write_header(output_, header);
}

void ReplayWriter::append(const ReplayFrame& frame) {
    if (frame.tick != last_tick_ + 1U) {
        throw std::invalid_argument("replay ticks must be contiguous and start at 1");
    }
    write_le(output_, frame.tick);
    write_le(output_, pack_input(frame.player_one));
    write_le(output_, pack_input(frame.player_two));
    write_le(output_, frame.state_hash);
    last_tick_ = frame.tick;
}

ReplayReader::ReplayReader(std::istream& input)
    : input_(input), header_(read_header(input_)) {}

const ReplayHeader& ReplayReader::header() const noexcept { return header_; }

bool ReplayReader::read_next(ReplayFrame& frame) {
    std::array<char, sizeof(Tick)> tick_bytes{};
    input_.read(tick_bytes.data(), static_cast<std::streamsize>(tick_bytes.size()));
    if (input_.gcount() == 0 && input_.eof()) return false;
    if (input_.gcount() != static_cast<std::streamsize>(tick_bytes.size())) {
        throw std::runtime_error("truncated replay frame tick");
    }

    Tick tick = 0;
    for (std::size_t index = 0; index < tick_bytes.size(); ++index) {
        tick |= static_cast<Tick>(static_cast<unsigned char>(tick_bytes[index])) << (index * 8U);
    }
    const std::uint8_t p1 = read_le<std::uint8_t>(input_);
    const std::uint8_t p2 = read_le<std::uint8_t>(input_);
    const std::uint64_t hash = read_le<std::uint64_t>(input_);
    if (tick != last_tick_ + 1U) {
        throw std::runtime_error("replay frame ticks are not contiguous");
    }

    frame = ReplayFrame{tick, unpack_input(p1), unpack_input(p2), hash};
    last_tick_ = tick;
    return true;
}

} // namespace potreby
