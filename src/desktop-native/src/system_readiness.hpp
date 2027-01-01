#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace dak::desktop {

enum class SignalState {
    ready,
    limited,
    unavailable,
    unknown
};

struct SignalSummary {
    std::size_t ready = 0U;
    std::size_t limited = 0U;
    std::size_t unavailable = 0U;
    std::size_t unknown = 0U;
};

SignalSummary summarize_signals(const std::vector<SignalState> &signals) noexcept;
std::optional<unsigned> storage_used_percent(std::uint64_t total_bytes,
                                             std::uint64_t available_bytes) noexcept;
SignalState storage_signal_state(std::uint64_t total_bytes,
                                 std::uint64_t available_bytes) noexcept;
const char *signal_state_name(SignalState state) noexcept;

} // namespace dak::desktop
