#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ventu::archive {

inline constexpr const char* PackManifestSchema = "ventusample.pack.v2";

enum class RightsStatus : std::uint8_t {
    Owned = 1,
    Licensed = 2,
    PublicDomain = 3,
    PermissionPending = 4,
    Restricted = 5,
    Unknown = 6
};

enum class ReplayStatus : std::uint8_t {
    NotRun = 1,
    ExactMatch = 2,
    WithinTolerance = 3,
    Mismatch = 4,
    NotReproducible = 5
};

struct SourceRight {
    std::string sourceId;
    std::string sourceSha256;
    RightsStatus rightsStatus{RightsStatus::Unknown};
    std::string licenseId;
};

struct AudioArchiveEvidence {
    std::string assetId;
    std::string packManifestSchema{PackManifestSchema};
    std::string packManifestSha256;
    std::string projectId;
    std::string presetId;
    std::string rendererId;
    std::string rendererRevision;
    std::string dspProfileId;
    std::uint64_t seed{};
    std::string parameterSetSha256;
    std::string outputFileSha256;
    std::string operationLogSha256;
    std::string renderedAtUtc;
    bool offlineDeterministic{true};
    std::vector<SourceRight> sourceRights;
    ReplayStatus replayStatus{ReplayStatus::NotRun};
    bool hasMeasuredError{false};
    double measuredError{};
    std::string comparisonMethod;
    std::string tolerancePolicy;
};

/// Validate the audio archive sidecar against the canonical pack.v2 identity.
/// The validator performs no rendering, file access, network access or capture.
bool validate(const AudioArchiveEvidence& evidence, std::string& error);

/// Stable JSON representation; all free-text fields are validated as tokens.
std::string canonicalJson(const AudioArchiveEvidence& evidence, std::string& error);

} // namespace ventu::archive
