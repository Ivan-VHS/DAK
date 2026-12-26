#include "host_telemetry.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>

int main()
{
    using dak::desktop::CpuCounters;
    using dak::desktop::calculate_cpu_usage_percent;

    const auto balanced = calculate_cpu_usage_percent(
        CpuCounters{100, 40}, CpuCounters{200, 80});
    assert(balanced.has_value());
    assert(std::abs(*balanced - 60.0) < 0.001);

    const auto idle = calculate_cpu_usage_percent(
        CpuCounters{100, 40}, CpuCounters{200, 140});
    assert(idle.has_value());
    assert(std::abs(*idle - 0.0) < 0.001);

    const auto full = calculate_cpu_usage_percent(
        CpuCounters{100, 40}, CpuCounters{200, 40});
    assert(full.has_value());
    assert(std::abs(*full - 100.0) < 0.001);

    assert(!calculate_cpu_usage_percent(
        CpuCounters{100, 40}, CpuCounters{100, 40}).has_value());
    assert(!calculate_cpu_usage_percent(
        CpuCounters{200, 80}, CpuCounters{100, 40}).has_value());
    assert(!calculate_cpu_usage_percent(
        CpuCounters{100, 40}, CpuCounters{200, 150}).has_value());
    assert(!calculate_cpu_usage_percent(
        CpuCounters{100, 50}, CpuCounters{200, 40}).has_value());

    const auto large = calculate_cpu_usage_percent(
        CpuCounters{std::numeric_limits<std::uint64_t>::max() - 2000,
                    std::numeric_limits<std::uint64_t>::max() - 1500},
        CpuCounters{std::numeric_limits<std::uint64_t>::max() - 1000,
                    std::numeric_limits<std::uint64_t>::max() - 1000});
    assert(large.has_value());
    assert(*large >= 0.0 && *large <= 100.0);

    dak::desktop::HostTelemetrySampler sampler;
    const auto snapshot = sampler.sample();
    if (snapshot.cpu.sample_available) {
        assert(snapshot.cpu.percent >= 0.0 && snapshot.cpu.percent <= 100.0);
    }
    if (snapshot.memory.sample_available) {
        assert(snapshot.memory.total_bytes > 0);
        assert(snapshot.memory.used_bytes <= snapshot.memory.total_bytes);
        assert(snapshot.memory.percent >= 0.0 && snapshot.memory.percent <= 100.0);
    }

    std::cout << "DAK host telemetry contract tests passed\n";
    return 0;
}
