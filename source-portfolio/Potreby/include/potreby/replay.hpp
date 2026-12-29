#pragma once

#include "potreby/combat_simulation.hpp"

#include <cstdint>
#include <iosfwd>

namespace potreby {

inline constexpr std::uint16_t kReplayFormatVersion = 1;
inline constexpr std::uint16_t kSimulationVersion = 1;

struct ReplayHeader {
    std::uint16_t format_version = kReplayFormatVersion;
    std::uint16_t simulation_version = kSimulationVersion;
    std::uint32_t tick_rate = kSimulationRateHz;
    std::uint32_t prng_version = kPrngAlgorithmVersion;
    std::uint64_t random_seed = 0x853c49e6748fea9bULL;
    Position player_one_position{250};
    Position player_two_position{750};
    HurtboxSpec player_one_hurtbox{};
    HurtboxSpec player_two_hurtbox{};
    std::int32_t player_one_health = 1000;
    std::int32_t player_two_health = 1000;
    MoveSpec move{};
};

struct ReplayFrame {
    Tick tick = 0;
    InputFrame player_one{};
    InputFrame player_two{};
    std::uint64_t state_hash = 0;

    friend constexpr bool operator==(const ReplayFrame&, const ReplayFrame&) noexcept = default;
};

class ReplayWriter final {
public:
    ReplayWriter(std::ostream& output, const ReplayHeader& header);
    void append(const ReplayFrame& frame);

private:
    std::ostream& output_;
    Tick last_tick_ = 0;
};

class ReplayReader final {
public:
    explicit ReplayReader(std::istream& input);
    [[nodiscard]] const ReplayHeader& header() const noexcept;
    [[nodiscard]] bool read_next(ReplayFrame& frame);

private:
    std::istream& input_;
    ReplayHeader header_{};
    Tick last_tick_ = 0;
};

} // namespace potreby
