#include "system_readiness.hpp"

#include <algorithm>

namespace dak::desktop {

SignalSummary summarize_signals(const std::vector<SignalState> &signals) noexcept
{
    SignalSummary summary;
    for (const SignalState signal : signals) {
        switch (signal) {
        case SignalState::ready: ++summary.ready; break;
        case SignalState::limited: ++summary.limited; break;
        case SignalState::unavailable: ++summary.unavailable; break;
        case SignalState::unknown: ++summary.unknown; break;
        }
    }
    return summary;
}

std::optional<unsigned> storage_used_percent(std::uint64_t total_bytes,
                                             std::uint64_t available_bytes) noexcept
{
    if (total_bytes == 0U || available_bytes > total_bytes) return std::nullopt;
    const std::uint64_t used_bytes = total_bytes - available_bytes;
    const long double ratio = static_cast<long double>(used_bytes) /
        static_cast<long double>(total_bytes);
    return std::min(static_cast<unsigned>(ratio * 100.0L), 100U);
}

SignalState storage_signal_state(std::uint64_t total_bytes,
                                 std::uint64_t available_bytes) noexcept
{
    if (total_bytes == 0U || available_bytes > total_bytes) return SignalState::unknown;
    return available_bytes <= total_bytes / 10U ? SignalState::limited : SignalState::ready;
}

const char *signal_state_name(SignalState state) noexcept
{
    switch (state) {
    case SignalState::ready: return "READY";
    case SignalState::limited: return "LIMITED";
    case SignalState::unavailable: return "UNAVAILABLE";
    case SignalState::unknown: return "UNKNOWN";
    }
    return "UNKNOWN";
}

} // namespace dak::desktop
