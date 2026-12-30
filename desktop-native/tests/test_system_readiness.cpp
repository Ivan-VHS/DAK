#include "system_readiness.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

int main()
{
    using dak::desktop::SignalState;

    const auto empty = dak::desktop::summarize_signals({});
    assert(empty.ready == 0U && empty.limited == 0U);
    assert(empty.unavailable == 0U && empty.unknown == 0U);

    const auto summary = dak::desktop::summarize_signals({
        SignalState::ready, SignalState::ready, SignalState::limited,
        SignalState::unavailable, SignalState::unknown, SignalState::unknown
    });
    assert(summary.ready == 2U);
    assert(summary.limited == 1U);
    assert(summary.unavailable == 1U);
    assert(summary.unknown == 2U);

    assert(dak::desktop::storage_used_percent(100U, 10U).value() == 90U);
    assert(dak::desktop::storage_used_percent(100U, 0U).value() == 100U);
    assert(dak::desktop::storage_used_percent(100U, 100U).value() == 0U);
    assert(!dak::desktop::storage_used_percent(0U, 0U).has_value());
    assert(!dak::desktop::storage_used_percent(100U, 101U).has_value());

    assert(dak::desktop::storage_signal_state(1000U, 101U) == SignalState::ready);
    assert(dak::desktop::storage_signal_state(1000U, 100U) == SignalState::limited);
    assert(dak::desktop::storage_signal_state(1000U, 0U) == SignalState::limited);
    assert(dak::desktop::storage_signal_state(0U, 0U) == SignalState::unknown);
    assert(dak::desktop::storage_signal_state(1000U, 1001U) == SignalState::unknown);

    assert(std::string(dak::desktop::signal_state_name(SignalState::ready)) == "READY");
    assert(std::string(dak::desktop::signal_state_name(SignalState::unknown)) == "UNKNOWN");

    std::cout << "DAK system readiness contract tests passed\n";
    return 0;
}
