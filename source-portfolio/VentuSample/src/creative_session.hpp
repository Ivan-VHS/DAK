#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu::session {

inline constexpr std::size_t MaxSources = 64u;
inline constexpr std::size_t MaxEvents = 2048u;
inline constexpr std::size_t MaxEventValueBytes = 256u;

struct SourceAsset {
    std::string assetId;
    std::string sha256;
    std::string licenseId;
};

struct SessionEvent {
    std::uint64_t sequence{};
    std::string kind;
    std::string target;
    std::string value;
};

/* A deterministic recipe and history. It stores hashes/IDs, never source audio bytes. */
struct CreativeSession {
    std::string sessionId;
    std::uint64_t seed{};
    std::string presetId;
    std::string presetVersion;
    std::uint32_t sampleRate{44100u};
    std::uint16_t bpm{93u};
    std::uint8_t bars{4u};
    std::uint8_t variations{1u};
    std::uint8_t swingPercent{58u};
    std::vector<SourceAsset> sources;
    std::vector<SessionEvent> events;
};

struct TimelineEdit {
    std::string target;
    std::string baseValue;
    std::string branchValue;
};

struct TimelineBranch {
    std::string branchId;
    std::string sessionId;
    std::size_t baseEventCount{};
    std::vector<TimelineEdit> edits;
};

enum class MergeState { Ready, NoChanges, Conflict };

struct MergePreview {
    MergeState state{MergeState::Conflict};
    std::vector<SessionEvent> stagedEvents;
    std::vector<std::string> conflicts;
};

bool validate(const CreativeSession& session, std::string& error);
bool validateBranch(const TimelineBranch& branch, std::string& error);
/* Three-way merge preview; it never mutates the current creative session. */
bool previewMerge(const TimelineBranch& branch, const CreativeSession& current,
                  MergePreview& preview, std::string& error);
bool registerSource(CreativeSession& session, const SourceAsset& source, std::string& error);
bool appendEvent(CreativeSession& session, const std::string& kind,
                 const std::string& target, const std::string& value,
                 std::string& error);
std::string canonicalJson(const CreativeSession& session, std::string& error);

} // namespace ventu::session
