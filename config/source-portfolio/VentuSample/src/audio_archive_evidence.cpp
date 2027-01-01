#include "audio_archive_evidence.hpp"

#include <cmath>
#include <iomanip>
#include <regex>
#include <sstream>

namespace ventu::archive {
namespace {

bool token(const std::string& value, std::size_t limit) {
    static const std::regex pattern("^[A-Za-z0-9][A-Za-z0-9._:/-]*$");
    return !value.empty() && value.size() <= limit && std::regex_match(value, pattern);
}

bool digest(const std::string& value) {
    if (value.size() != 64u) return false;
    for (const char ch : value) {
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
    }
    return true;
}

const char* rightsName(RightsStatus value) {
    switch (value) {
        case RightsStatus::Owned: return "owned";
        case RightsStatus::Licensed: return "licensed";
        case RightsStatus::PublicDomain: return "public_domain";
        case RightsStatus::PermissionPending: return "permission_pending";
        case RightsStatus::Restricted: return "restricted";
        case RightsStatus::Unknown: return "unknown";
        default: return nullptr;
    }
}

const char* replayName(ReplayStatus value) {
    switch (value) {
        case ReplayStatus::NotRun: return "not_run";
        case ReplayStatus::ExactMatch: return "exact_match";
        case ReplayStatus::WithinTolerance: return "within_tolerance";
        case ReplayStatus::Mismatch: return "mismatch";
        case ReplayStatus::NotReproducible: return "not_reproducible";
        default: return nullptr;
    }
}

bool utcTimestamp(const std::string& value) {
    if (value.size() != 20u || value[4] != '-' || value[7] != '-' ||
        value[10] != 'T' || value[13] != ':' || value[16] != ':' || value[19] != 'Z') {
        return false;
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16 || i == 19) continue;
        if (value[i] < '0' || value[i] > '9') return false;
    }
    return true;
}

} // namespace

bool validate(const AudioArchiveEvidence& evidence, std::string& error) {
    error.clear();
    if (!token(evidence.assetId, 160u) ||
        evidence.packManifestSchema != PackManifestSchema ||
        !digest(evidence.packManifestSha256)) {
        error = "asset identity must reference the canonical pack.v2 manifest by SHA-256.";
        return false;
    }
    if (!token(evidence.projectId, 160u) || !token(evidence.presetId, 160u) ||
        !token(evidence.rendererId, 160u) ||
        !token(evidence.rendererRevision, 160u) ||
        !token(evidence.dspProfileId, 160u) ||
        !digest(evidence.parameterSetSha256) ||
        !digest(evidence.outputFileSha256) ||
        !digest(evidence.operationLogSha256)) {
        error = "renderer identity, parameter, output and operation hashes are required.";
        return false;
    }
    if (evidence.seed > 9007199254740991ull) {
        error = "seed exceeds the interoperable JSON integer range.";
        return false;
    }
    if (!utcTimestamp(evidence.renderedAtUtc) || !evidence.offlineDeterministic) {
        error = "archive evidence requires a UTC timestamp and offline deterministic mode.";
        return false;
    }
    if (evidence.sourceRights.size() > 4096u) {
        error = "source-rights list exceeds the configured bound.";
        return false;
    }
    for (const auto& source : evidence.sourceRights) {
        if (!token(source.sourceId, 160u) || !digest(source.sourceSha256) ||
            rightsName(source.rightsStatus) == nullptr) {
            error = "source-rights entries require identity, digest and a known rights state.";
            return false;
        }
        if (!source.licenseId.empty() && !token(source.licenseId, 160u)) {
            error = "license identifiers must be bounded tokens.";
            return false;
        }
    }
    if (replayName(evidence.replayStatus) == nullptr ||
        !token(evidence.comparisonMethod, 128u) ||
        !token(evidence.tolerancePolicy, 128u)) {
        error = "replay status, comparison method and tolerance policy must be explicit.";
        return false;
    }
    if (evidence.hasMeasuredError &&
        (!std::isfinite(evidence.measuredError) || evidence.measuredError < 0.0)) {
        error = "measured replay error must be finite and non-negative.";
        return false;
    }
    if ((evidence.replayStatus == ReplayStatus::ExactMatch ||
         evidence.replayStatus == ReplayStatus::WithinTolerance ||
         evidence.replayStatus == ReplayStatus::Mismatch) && !evidence.hasMeasuredError) {
        error = "completed replay comparisons require a measured error.";
        return false;
    }
    if (evidence.replayStatus == ReplayStatus::NotRun && evidence.hasMeasuredError) {
        error = "not_run replay state cannot include a measured comparison error.";
        return false;
    }
    return true;
}

std::string canonicalJson(const AudioArchiveEvidence& evidence, std::string& error) {
    if (!validate(evidence, error)) return {};
    std::ostringstream output;
    output << std::setprecision(17) << "{"
           << "\"schema\":\"ventusample.audio-archive.v1\","
           << "\"asset_id\":\"" << evidence.assetId << "\","
           << "\"pack_manifest_schema\":\"" << evidence.packManifestSchema << "\","
           << "\"pack_manifest_sha256\":\"" << evidence.packManifestSha256 << "\","
           << "\"render\":{"
           << "\"engine_id\":\"" << evidence.rendererId << "\","
           << "\"engine_revision\":\"" << evidence.rendererRevision << "\","
           << "\"dsp_profile_id\":\"" << evidence.dspProfileId << "\","
           << "\"seed\":" << evidence.seed << ","
           << "\"parameter_set_sha256\":\"" << evidence.parameterSetSha256 << "\","
           << "\"rendered_at_utc\":\"" << evidence.renderedAtUtc << "\","
           << "\"mode\":\"offline_deterministic\"},"
           << "\"provenance\":{"
           << "\"project_id\":\"" << evidence.projectId << "\","
           << "\"preset_id\":\"" << evidence.presetId << "\","
           << "\"operation_log_sha256\":\"" << evidence.operationLogSha256 << "\"},"
           << "\"integrity\":{"
           << "\"algorithm\":\"SHA-256\","
           << "\"file_sha256\":\"" << evidence.outputFileSha256 << "\"},"
           << "\"source_rights\":[";
    for (std::size_t index = 0; index < evidence.sourceRights.size(); ++index) {
        const auto& source = evidence.sourceRights[index];
        if (index != 0u) output << ",";
        output << "{"
               << "\"source_id\":\"" << source.sourceId << "\","
               << "\"source_sha256\":\"" << source.sourceSha256 << "\","
               << "\"rights_status\":\"" << rightsName(source.rightsStatus) << "\"";
        if (!source.licenseId.empty()) {
            output << ",\"license_id\":\"" << source.licenseId << "\"";
        }
        output << "}";
    }
    output << "],"
           << "\"verification\":{"
           << "\"replay_status\":\"" << replayName(evidence.replayStatus) << "\","
           << "\"comparison_method\":\"" << evidence.comparisonMethod << "\","
           << "\"tolerance_policy\":\"" << evidence.tolerancePolicy << "\"";
    if (evidence.hasMeasuredError) output << ",\"measured_error\":" << evidence.measuredError;
    output << "}}";
    return output.str();
}

} // namespace ventu::archive
