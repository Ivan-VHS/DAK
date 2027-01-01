#include "creative_session.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace ventu::session {
namespace {

bool token(const std::string& value, std::size_t limit) {
    if (value.empty() || value.size() > limit) return false;
    for (const unsigned char ch : value) {
        const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        const bool digit = ch >= '0' && ch <= '9';
        if (!alpha && !digit && ch != '.' && ch != '_' && ch != '-') return false;
    }
    return true;
}

bool digest(const std::string& value) {
    if (value.size() != 64u) return false;
    for (const char ch : value) {
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) return false;
    }
    return true;
}

bool supportedSampleRate(std::uint32_t value) {
    return value == 22050u || value == 44100u || value == 48000u || value == 96000u;
}

bool eventValueValid(const std::string& value) {
    if (value.size() > MaxEventValueBytes) return false;
    for (const unsigned char ch : value) {
        if (ch < 0x20u || ch > 0x7eu) return false;
    }
    return true;
}

std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            default:
                if (ch < 0x20u) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<unsigned int>(ch) << std::dec;
                } else {
                    out << static_cast<char>(ch);
                }
                break;
        }
    }
    return out.str();
}

} // namespace

bool validate(const CreativeSession& session, std::string& error) {
    error.clear();
    if (!token(session.sessionId, 64u) || !token(session.presetId, 64u) ||
        !token(session.presetVersion, 32u)) {
        error = "session and preset identity fields must be bounded ASCII tokens.";
        return false;
    }
    if (!supportedSampleRate(session.sampleRate)) {
        error = "sample rate must be one of 22050, 44100, 48000 or 96000 Hz.";
        return false;
    }
    if (session.bpm < 60u || session.bpm > 190u || session.bars == 0u ||
        session.bars > 16u || session.variations == 0u || session.variations > 32u ||
        session.swingPercent < 50u || session.swingPercent > 68u) {
        error = "session timing is outside the supported BPM, bar, variation or swing bounds.";
        return false;
    }
    if (session.sources.size() > MaxSources || session.events.size() > MaxEvents) {
        error = "session source or event limit exceeded.";
        return false;
    }
    for (std::size_t i = 0u; i < session.sources.size(); ++i) {
        const auto& source = session.sources[i];
        if (!token(source.assetId, 128u) || !digest(source.sha256) ||
            !token(source.licenseId, 64u)) {
            error = "source asset identity, SHA-256 or license identifier is invalid.";
            return false;
        }
        for (std::size_t j = i + 1u; j < session.sources.size(); ++j) {
            if (source.assetId == session.sources[j].assetId) {
                error = "source asset IDs must be unique within a session.";
                return false;
            }
        }
    }
    for (std::size_t i = 0u; i < session.events.size(); ++i) {
        const auto& event = session.events[i];
        if (event.sequence != static_cast<std::uint64_t>(i) + 1u ||
            !token(event.kind, 64u) || !token(event.target, 128u) ||
            !eventValueValid(event.value)) {
            error = "session events must have contiguous sequences and bounded valid fields.";
            return false;
        }
    }
    return true;
}

bool registerSource(CreativeSession& session, const SourceAsset& source, std::string& error) {
    error.clear();
    if (!validate(session, error)) return false;
    if (!token(source.assetId, 128u) || !digest(source.sha256) || !token(source.licenseId, 64u)) {
        error = "source asset identity, SHA-256 or license identifier is invalid.";
        return false;
    }
    if (session.sources.size() >= MaxSources) {
        error = "session source limit reached.";
        return false;
    }
    const auto duplicate = std::find_if(session.sources.begin(), session.sources.end(),
        [&](const SourceAsset& item) { return item.assetId == source.assetId; });
    if (duplicate != session.sources.end()) {
        error = "source asset ID is already registered.";
        return false;
    }
    session.sources.push_back(source);
    return true;
}

bool appendEvent(CreativeSession& session, const std::string& kind,
                 const std::string& target, const std::string& value,
                 std::string& error) {
    error.clear();
    if (!validate(session, error)) return false;
    if (!token(kind, 64u) || !token(target, 128u) || !eventValueValid(value)) {
        error = "event kind, target or value is invalid or exceeds its bound.";
        return false;
    }
    if (session.events.size() >= MaxEvents) {
        error = "session event limit reached.";
        return false;
    }
    if (!session.events.empty() && session.events.back().sequence == UINT64_MAX) {
        error = "session event sequence exhausted.";
        return false;
    }
    const std::uint64_t sequence = session.events.empty() ? 1u : session.events.back().sequence + 1u;
    session.events.push_back(SessionEvent{sequence, kind, target, value});
    return true;
}

std::string canonicalJson(const CreativeSession& session, std::string& error) {
    if (!validate(session, error)) return {};
    std::ostringstream out;
    out << "{\"schema\":\"ventusample.creative-session.v1\",\"version\":1"
        << ",\"session_id\":\"" << jsonEscape(session.sessionId) << '"'
        << ",\"seed\":" << session.seed
        << ",\"preset_id\":\"" << jsonEscape(session.presetId) << '"'
        << ",\"preset_version\":\"" << jsonEscape(session.presetVersion) << '"'
        << ",\"sample_rate_hz\":" << session.sampleRate
        << ",\"bpm\":" << session.bpm
        << ",\"bars\":" << static_cast<unsigned int>(session.bars)
        << ",\"variations\":" << static_cast<unsigned int>(session.variations)
        << ",\"swing_percent\":" << static_cast<unsigned int>(session.swingPercent)
        << ",\"sources\":[";
    for (std::size_t i = 0u; i < session.sources.size(); ++i) {
        const auto& source = session.sources[i];
        if (i != 0u) out << ',';
        out << "{\"asset_id\":\"" << jsonEscape(source.assetId)
            << "\",\"sha256\":\"" << source.sha256
            << "\",\"license_id\":\"" << jsonEscape(source.licenseId) << "\"}";
    }
    out << "],\"events\":[";
    for (std::size_t i = 0u; i < session.events.size(); ++i) {
        const auto& event = session.events[i];
        if (i != 0u) out << ',';
        out << "{\"sequence\":" << event.sequence
            << ",\"kind\":\"" << jsonEscape(event.kind)
            << "\",\"target\":\"" << jsonEscape(event.target)
            << "\",\"value\":\"" << jsonEscape(event.value) << "\"}";
    }
    out << "]}";
    return out.str();
}

} // namespace ventu::session

namespace ventu::session {

bool validateBranch(const TimelineBranch& branch, std::string& error) {
    error.clear();
    if (!token(branch.branchId, 64u) || !token(branch.sessionId, 64u)) {
        error = "branch and session identifiers must be bounded ASCII tokens.";
        return false;
    }
    if (branch.edits.empty() || branch.edits.size() > 64u) {
        error = "timeline branch must contain between one and 64 edits.";
        return false;
    }
    if (branch.baseEventCount > MaxEvents) {
        error = "branch base event count exceeds the session limit.";
        return false;
    }
    for (std::size_t i = 0u; i < branch.edits.size(); ++i) {
        const auto& edit = branch.edits[i];
        if (!token(edit.target, 128u) || !eventValueValid(edit.baseValue) ||
            !eventValueValid(edit.branchValue)) {
            error = "branch edit target or values are invalid.";
            return false;
        }
        for (std::size_t j = i + 1u; j < branch.edits.size(); ++j) {
            if (edit.target == branch.edits[j].target) {
                error = "a branch may edit each event target only once.";
                return false;
            }
        }
    }
    return true;
}

bool previewMerge(const TimelineBranch& branch, const CreativeSession& current,
                  MergePreview& preview, std::string& error) {
    error.clear();
    preview = MergePreview{};
    if (!validate(current, error) || !validateBranch(branch, error)) return false;
    if (branch.sessionId != current.sessionId ||
        branch.baseEventCount > current.events.size()) {
        error = "branch does not belong to this session history.";
        return false;
    }

    for (const auto& edit : branch.edits) {
        const SessionEvent* latest = nullptr;
        for (const auto& event : current.events) {
            if (event.target == edit.target) latest = &event;
        }
        if (latest == nullptr) {
            preview.conflicts.push_back(edit.target + ":missing_target");
            continue;
        }
        if (latest->value == edit.branchValue) continue;
        if (latest->value != edit.baseValue) {
            preview.conflicts.push_back(edit.target + ":changed_since_fork");
        }
    }

    if (!preview.conflicts.empty()) {
        preview.state = MergeState::Conflict;
        return true;
    }

    std::size_t nextEdit = 0u;
    for (const auto& edit : branch.edits) {
        const SessionEvent* latest = nullptr;
        for (const auto& event : current.events) {
            if (event.target == edit.target) latest = &event;
        }
        if (latest == nullptr || latest->value == edit.branchValue) continue;
        if (current.events.size() + nextEdit >= MaxEvents) {
            error = "merge preview would exceed the session event limit.";
            preview.stagedEvents.clear();
            return false;
        }
        preview.stagedEvents.push_back(SessionEvent{
            static_cast<std::uint64_t>(current.events.size() + nextEdit + 1u),
            "timeline.merge", edit.target, edit.branchValue
        });
        ++nextEdit;
    }
    preview.state = preview.stagedEvents.empty() ? MergeState::NoChanges : MergeState::Ready;
    return true;
}


} // namespace ventu::session
