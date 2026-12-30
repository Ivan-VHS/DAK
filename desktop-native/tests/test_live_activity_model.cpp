#include "live_activity_model.hpp"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
int failures = 0;
void expect(bool condition, const char *message)
{
    if (condition) return;
    std::cerr << "FAIL: " << message << '\n';
    ++failures;
}
}

int main()
{
    LiveActivityModel model;
    expect(model.begin("", 100) == 0, "empty labels are rejected");
    expect(model.begin("   ", 100) == 0, "whitespace labels are rejected");
    expect(model.begin("task", -1) == 0, "negative start times are rejected");
    expect(model.begin("task", 100, -1) == 0, "negative PIDs are rejected");
    expect(model.begin(std::string(LiveActivityModel::MaxLabelBytes + 1, 'x'), 100) == 0,
           "oversized labels are rejected");

    const std::uint64_t renderId = model.begin("  Renderer  ", 1000, 4242);
    expect(renderId != 0, "a valid activity starts");
    expect(model.activeCount() == 1, "running activity is counted");
    expect(model.records().back().label == "Renderer", "labels are trimmed");
    expect(LiveActivityModel::elapsedMs(model.records().back(), 3500) == 2500,
           "running duration uses the current time");
    expect(model.complete(renderId, 0, false, 5000), "successful completion is recorded");
    expect(model.records().back().state == LiveActivityState::Completed,
           "zero exit code is completed");
    expect(LiveActivityModel::elapsedMs(model.records().back(), 9000) == 4000,
           "completed duration is frozen at exit");
    expect(!model.complete(renderId, 0, false, 6000), "completion is idempotently rejected");

    const std::uint64_t failedId = model.begin("Indexer", 6000, 4243);
    expect(model.complete(failedId, 7, false, 5500), "failed completion is accepted");
    expect(model.records().back().state == LiveActivityState::Failed,
           "nonzero exit code is failed");
    expect(model.records().back().finishedAtMs == 6000,
           "finish time cannot precede start time");

    const std::uint64_t crashedId = model.begin("Worker", 7000, 4244);
    expect(model.complete(crashedId, -1, true, 7100), "crashed completion is accepted");
    expect(model.records().back().state == LiveActivityState::Crashed,
           "crash state is distinct from ordinary failure");

    LiveActivityModel bounded;
    std::vector<std::uint64_t> ids;
    for (std::size_t index = 0; index < LiveActivityModel::MaxRecords; ++index) {
        ids.push_back(bounded.begin("Worker", static_cast<std::int64_t>(index + 1), 5000));
    }
    expect(bounded.records().size() == LiveActivityModel::MaxRecords,
           "history stays within its fixed bound");
    expect(bounded.begin("Overflow", 1000, 6000) == 0,
           "the model refuses to evict an active process");
    expect(bounded.complete(ids.front(), 0, false, 100), "oldest activity can finish");
    const std::uint64_t replacementId = bounded.begin("Replacement", 1000, 6001);
    expect(replacementId != 0, "a finished record makes room for a new activity");
    expect(bounded.records().size() == LiveActivityModel::MaxRecords,
           "pruning preserves the fixed record limit");
    expect(bounded.records().front().id != ids.front(),
           "the oldest finished record is pruned first");
    expect(bounded.complete(replacementId, 0, false, 2000),
           "replacement can also be completed");
    bounded.clearFinished();
    expect(bounded.records().size() == LiveActivityModel::MaxRecords - 1,
           "history clearing retains active records");
    expect(bounded.activeCount() == LiveActivityModel::MaxRecords - 1,
           "active records survive history clearing");

    if (failures != 0) {
        std::cerr << failures << " live activity checks failed.\n";
        return 1;
    }
    std::cout << "Live Activity Model passed: bounded records, lifecycle, duration and pruning.\n";
    return 0;
}
