#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class LiveActivityState { Running, Completed, Failed, Crashed };

struct LiveActivityRecord {
    std::uint64_t id = 0;
    std::string label;
    std::int64_t startedAtMs = 0;
    std::int64_t finishedAtMs = 0;
    std::int64_t processId = 0;
    int exitCode = 0;
    LiveActivityState state = LiveActivityState::Running;
};

class LiveActivityModel final {
public:
    static constexpr std::size_t MaxRecords = 32;
    static constexpr std::size_t MaxLabelBytes = 160;

    std::uint64_t begin(std::string label, std::int64_t startedAtMs,
                        std::int64_t processId = 0);
    bool complete(std::uint64_t id, int exitCode, bool crashed,
                  std::int64_t finishedAtMs);
    void clearFinished() noexcept;
    std::size_t activeCount() const noexcept;
    const std::vector<LiveActivityRecord> &records() const noexcept;
    static std::int64_t elapsedMs(const LiveActivityRecord &record,
                                  std::int64_t nowMs) noexcept;
private:
    std::vector<LiveActivityRecord> records_;
    std::uint64_t nextId_ = 1;
};
