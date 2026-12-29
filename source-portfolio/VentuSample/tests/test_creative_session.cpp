#include "creative_session.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::session::CreativeSession sample() {
    ventu::session::CreativeSession session;
    session.sessionId = "session-001";
    session.seed = 2500u;
    session.presetId = "east-coast-93";
    session.presetVersion = "1.0.0";
    session.sampleRate = 44100u;
    session.bpm = 93u;
    session.bars = 4u;
    session.variations = 8u;
    session.swingPercent = 58u;
    return session;
}
}

int main() {
    std::string error;
    auto session = sample();
    require(ventu::session::validate(session, error), "default session must validate");
    require(ventu::session::registerSource(session,
        {"sample-one", std::string(64, 'a'), "user-owned"}, error),
        "source with explicit hash and license must register");
    require(!ventu::session::registerSource(session,
        {"sample-one", std::string(64, 'b'), "user-owned"}, error),
        "duplicate source IDs must be rejected");
    require(ventu::session::appendEvent(session, "parameter.change", "bpm", "93", error),
        "session event must append");
    require(ventu::session::appendEvent(session, "render.request", "variation.1", "seed=2500", error),
        "second event must append");
    const auto first = ventu::session::canonicalJson(session, error);
    require(!first.empty() && error.empty(), "valid session must serialize");
    require(first == ventu::session::canonicalJson(session, error),
        "canonical session encoding must be deterministic");
    require(first.find("ventusample.creative-session.v1") != std::string::npos,
        "schema identity must be explicit");
    require(first.find(std::string(64, 'a')) != std::string::npos,
        "source digest must remain in session evidence");

    auto invalid = sample();
    invalid.bpm = 250u;
    require(!ventu::session::validate(invalid, error), "out-of-range BPM must fail");
    invalid = sample();
    require(!ventu::session::registerSource(invalid,
        {"bad", "not-a-digest", "unknown"}, error), "invalid source digest must fail");
    invalid = sample();
    require(!ventu::session::appendEvent(invalid, "bad kind", "target", "x", error),
        "unbounded event identifiers must fail");
    require(!ventu::session::appendEvent(invalid, "parameter.change", "bpm", "bad\nvalue", error),
        "control characters must fail");
    std::cout << "VentuSample creative session tests passed.\n";
    auto timelineBase = sample();
    require(ventu::session::appendEvent(timelineBase, "parameter.change", "bpm", "93", error),
        "timeline base event must append");
    ventu::session::TimelineBranch branch;
    branch.branchId = "branch-100-bpm";
    branch.sessionId = timelineBase.sessionId;
    branch.baseEventCount = timelineBase.events.size();
    branch.edits.push_back({"bpm", "93", "100"});
    require(ventu::session::validateBranch(branch, error), "valid creative branch must validate");

    ventu::session::MergePreview merge;
    require(ventu::session::previewMerge(branch, timelineBase, merge, error),
        "clean branch merge preview must be computed");
    require(merge.state == ventu::session::MergeState::Ready &&
            merge.stagedEvents.size() == 1u && merge.stagedEvents[0].value == "100",
        "non-conflicting branch must produce a staged merge event");
    require(timelineBase.events.size() == 1u && timelineBase.events[0].value == "93",
        "merge preview must not mutate the source session");

    auto concurrentlyEdited = timelineBase;
    require(ventu::session::appendEvent(concurrentlyEdited, "parameter.change", "bpm", "105", error),
        "concurrent edit must append");
    require(ventu::session::previewMerge(branch, concurrentlyEdited, merge, error),
        "conflicting branch merge preview must be computed");
    require(merge.state == ventu::session::MergeState::Conflict &&
            merge.stagedEvents.empty() && !merge.conflicts.empty(),
        "concurrent target edit must be surfaced instead of overwritten");

    auto alreadyApplied = timelineBase;
    require(ventu::session::appendEvent(alreadyApplied, "parameter.change", "bpm", "100", error),
        "already-applied branch value must append");
    require(ventu::session::previewMerge(branch, alreadyApplied, merge, error),
        "idempotent merge preview must be computed");
    require(merge.state == ventu::session::MergeState::NoChanges,
        "branch already present in current history must be a no-op");

    branch.edits.push_back({"bpm", "100", "110"});
    require(!ventu::session::validateBranch(branch, error),
        "duplicate target edits in one branch must fail");

    return 0;
}
