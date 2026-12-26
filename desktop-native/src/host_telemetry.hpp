#pragma once

#include <cstdint>
#include <optional>

namespace dak::desktop {

struct CpuCounters {
    std::uint64_t total_ticks = 0;
    std::uint64_t idle_ticks = 0;
};

struct HostMetric {
    bool provider_available = false;
    bool sample_available = false;
    double percent = 0.0;
    std::uint64_t used_bytes = 0;
    std::uint64_t total_bytes = 0;
};

struct HostTelemetrySnapshot {
    HostMetric cpu;
    HostMetric memory;
};

std::optional<double> calculate_cpu_usage_percent(
    const CpuCounters &previous,
    const CpuCounters &current) noexcept;

class HostTelemetrySampler final {
public:
    HostTelemetrySnapshot sample();

private:
    std::optional<CpuCounters> previous_cpu_;
};

} // namespace dak::desktop
