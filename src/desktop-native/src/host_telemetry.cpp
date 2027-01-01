#include "host_telemetry.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace dak::desktop {
namespace {

bool checked_add(std::uint64_t left, std::uint64_t right, std::uint64_t &result) noexcept
{
    if (right > std::numeric_limits<std::uint64_t>::max() - left) {
        return false;
    }
    result = left + right;
    return true;
}

std::optional<CpuCounters> read_cpu_counters()
{
#ifdef _WIN32
    FILETIME idle_time{};
    FILETIME kernel_time{};
    FILETIME user_time{};
    if (!GetSystemTimes(&idle_time, &kernel_time, &user_time)) {
        return std::nullopt;
    }

    const auto to_ticks = [](const FILETIME &value) {
        ULARGE_INTEGER ticks{};
        ticks.LowPart = value.dwLowDateTime;
        ticks.HighPart = value.dwHighDateTime;
        return static_cast<std::uint64_t>(ticks.QuadPart);
    };

    std::uint64_t total = 0;
    if (!checked_add(to_ticks(kernel_time), to_ticks(user_time), total)) {
        return std::nullopt;
    }
    const std::uint64_t idle = to_ticks(idle_time);
    if (total == 0 || idle > total) {
        return std::nullopt;
    }
    return CpuCounters{total, idle};
#elif defined(__linux__)
    std::ifstream stat_file("/proc/stat");
    std::string label;
    if (!(stat_file >> label) || label != "cpu") {
        return std::nullopt;
    }

    // Linux reports user, nice, system, idle, iowait, irq, softirq and steal.
    // Guest counters are already included in user/nice and must not be added again.
    std::array<std::uint64_t, 8> values{};
    for (std::size_t index = 0; index < 4; ++index) {
        if (!(stat_file >> values[index])) {
            return std::nullopt;
        }
    }
    for (std::size_t index = 4; index < values.size(); ++index) {
        if (!(stat_file >> values[index])) {
            values[index] = 0;
        }
    }

    std::uint64_t total = 0;
    for (const std::uint64_t value : values) {
        if (!checked_add(total, value, total)) {
            return std::nullopt;
        }
    }
    std::uint64_t idle = 0;
    if (!checked_add(values[3], values[4], idle) || total == 0 || idle > total) {
        return std::nullopt;
    }
    return CpuCounters{total, idle};
#else
    return std::nullopt;
#endif
}

std::optional<std::pair<std::uint64_t, std::uint64_t>> read_memory_bytes()
{
#ifdef _WIN32
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status) || status.ullTotalPhys == 0 ||
        status.ullAvailPhys > status.ullTotalPhys) {
        return std::nullopt;
    }
    return std::make_pair(
        status.ullTotalPhys - status.ullAvailPhys,
        status.ullTotalPhys);
#elif defined(__linux__)
    std::ifstream meminfo("/proc/meminfo");
    if (!meminfo.is_open()) {
        return std::nullopt;
    }

    std::uint64_t total_kib = 0;
    std::uint64_t available_kib = 0;
    bool has_total = false;
    bool has_available = false;
    std::string line;

    while (std::getline(meminfo, line)) {
        std::istringstream fields(line);
        std::string key;
        std::uint64_t value = 0;
        std::string unit;
        if (!(fields >> key >> value >> unit) || unit != "kB") {
            continue;
        }
        if (key == "MemTotal:") {
            total_kib = value;
            has_total = true;
        } else if (key == "MemAvailable:") {
            available_kib = value;
            has_available = true;
        }
        if (has_total && has_available) {
            break;
        }
    }

    constexpr std::uint64_t bytes_per_kib = 1024;
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    if (!has_total || !has_available || total_kib == 0 ||
        total_kib > maximum / bytes_per_kib ||
        available_kib > total_kib) {
        return std::nullopt;
    }

    const std::uint64_t total = total_kib * bytes_per_kib;
    const std::uint64_t available = available_kib * bytes_per_kib;
    return std::make_pair(total - available, total);
#else
    return std::nullopt;
#endif
}

} // namespace

std::optional<double> calculate_cpu_usage_percent(
    const CpuCounters &previous,
    const CpuCounters &current) noexcept
{
    if (current.total_ticks < previous.total_ticks ||
        current.idle_ticks < previous.idle_ticks ||
        current.idle_ticks > current.total_ticks) {
        return std::nullopt;
    }

    const std::uint64_t total_delta = current.total_ticks - previous.total_ticks;
    const std::uint64_t idle_delta = current.idle_ticks - previous.idle_ticks;
    if (total_delta == 0 || idle_delta > total_delta) {
        return std::nullopt;
    }

    const long double busy_delta =
        static_cast<long double>(total_delta - idle_delta);
    const long double percent =
        (busy_delta * 100.0L) / static_cast<long double>(total_delta);
    if (percent < 0.0L || percent > 100.0L) {
        return std::nullopt;
    }
    return static_cast<double>(percent);
}

HostTelemetrySnapshot HostTelemetrySampler::sample()
{
    HostTelemetrySnapshot snapshot;

    const auto current_cpu = read_cpu_counters();
    if (current_cpu.has_value()) {
        snapshot.cpu.provider_available = true;
        if (previous_cpu_.has_value()) {
            const auto percent = calculate_cpu_usage_percent(*previous_cpu_, *current_cpu);
            if (percent.has_value()) {
                snapshot.cpu.sample_available = true;
                snapshot.cpu.percent = *percent;
            }
        }
        previous_cpu_ = current_cpu;
    } else {
        // A failed read invalidates the baseline; do not calculate across a gap.
        previous_cpu_.reset();
    }

    const auto memory = read_memory_bytes();
    if (memory.has_value()) {
        snapshot.memory.provider_available = true;
        snapshot.memory.sample_available = true;
        snapshot.memory.used_bytes = memory->first;
        snapshot.memory.total_bytes = memory->second;
        snapshot.memory.percent = memory->second == 0
            ? 0.0
            : (static_cast<double>(memory->first) * 100.0) /
                static_cast<double>(memory->second);
        snapshot.memory.percent = std::clamp(snapshot.memory.percent, 0.0, 100.0);
    }

    return snapshot;
}

} // namespace dak::desktop
