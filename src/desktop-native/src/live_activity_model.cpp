#include "live_activity_model.hpp"
#include <algorithm>
#include <utility>

std::uint64_t LiveActivityModel::begin(std::string label,
                                       std::int64_t startedAtMs,
                                       std::int64_t processId)
{
    const std::size_t first = label.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || startedAtMs < 0 || processId < 0) return 0;
    const std::size_t last = label.find_last_not_of(" \t\r\n");
    label = label.substr(first, last - first + 1);
    if (label.empty() || label.size() > MaxLabelBytes || nextId_ == 0) return 0;

    if (records_.size() >= MaxRecords) {
        const auto finished = std::find_if(records_.begin(), records_.end(),
            [](const LiveActivityRecord &record) {
                return record.state != LiveActivityState::Running;
            });
        if (finished == records_.end()) return 0;
        records_.erase(finished);
    }

    const std::uint64_t id = nextId_++;
    records_.push_back({id, std::move(label), startedAtMs, 0, processId, 0,
                        LiveActivityState::Running});
    return id;
}

bool LiveActivityModel::complete(std::uint64_t id, int exitCode, bool crashed,
                                 std::int64_t finishedAtMs)
{
    const auto found = std::find_if(records_.begin(), records_.end(),
        [id](const LiveActivityRecord &record) { return record.id == id; });
    if (found == records_.end() || found->state != LiveActivityState::Running) return false;
    found->finishedAtMs = std::max(found->startedAtMs, finishedAtMs);
    found->exitCode = exitCode;
    found->state = crashed ? LiveActivityState::Crashed
        : (exitCode == 0 ? LiveActivityState::Completed : LiveActivityState::Failed);
    return true;
}

void LiveActivityModel::clearFinished() noexcept
{
    records_.erase(std::remove_if(records_.begin(), records_.end(),
        [](const LiveActivityRecord &record) {
            return record.state != LiveActivityState::Running;
        }), records_.end());
}

std::size_t LiveActivityModel::activeCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(records_.begin(), records_.end(),
        [](const LiveActivityRecord &record) {
            return record.state == LiveActivityState::Running;
        }));
}

const std::vector<LiveActivityRecord> &LiveActivityModel::records() const noexcept
{
    return records_;
}

std::int64_t LiveActivityModel::elapsedMs(const LiveActivityRecord &record,
                                          std::int64_t nowMs) noexcept
{
    const std::int64_t end = record.state == LiveActivityState::Running
        ? nowMs : record.finishedAtMs;
    return end > record.startedAtMs ? end - record.startedAtMs : 0;
}
