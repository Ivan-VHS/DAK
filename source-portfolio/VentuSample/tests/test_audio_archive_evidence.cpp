#include "audio_archive_evidence.hpp"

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

ventu::archive::AudioArchiveEvidence validArchive() {
    using namespace ventu::archive;
    AudioArchiveEvidence evidence;
    evidence.assetId = "asset-001";
    evidence.packManifestSha256 = std::string(64, 'a');
    evidence.projectId = "project-001";
    evidence.presetId = "preset-001";
    evidence.rendererId = "offline-renderer";
    evidence.rendererRevision = "v1.2.3";
    evidence.dspProfileId = "dipset-boomtrap";
    evidence.seed = 42;
    evidence.parameterSetSha256 = std::string(64, 'b');
    evidence.outputFileSha256 = std::string(64, 'c');
    evidence.operationLogSha256 = std::string(64, 'd');
    evidence.renderedAtUtc = "2026-12-05T00:00:00Z";
    evidence.comparisonMethod = "sample.aligned.rmse.v1";
    evidence.tolerancePolicy = "exact.float32.v1";
    evidence.sourceRights.push_back(SourceRight{
        "source-loop-1", std::string(64, 'e'), RightsStatus::Licensed, "license-001"
    });
    return evidence;
}
}

int main() {
    using namespace ventu::archive;
    std::string error;
    auto archive = validArchive();
    require(validate(archive, error), "valid pack.v2 sidecar must pass");
    const auto first = canonicalJson(archive, error);
    require(!first.empty() && error.empty(), "valid sidecar must serialize");
    require(first.find("\"pack_manifest_schema\":\"ventusample.pack.v2\"") != std::string::npos,
            "sidecar must reference canonical pack.v2");
    require(first == canonicalJson(archive, error), "canonical sidecar must be deterministic");
    require(first.find("\\\"project_id\\\":\\\"project-001\\\"") != std::string::npos,
            "archive sidecar must preserve project provenance");
    require(first.find("\\\"preset_id\\\":\\\"preset-001\\\"") != std::string::npos,
            "archive sidecar must preserve preset provenance");

    auto bad = archive;
    bad.seed = 9007199254740992ull;
    require(!validate(bad, error), "seed must fit the interoperable JSON integer range");

    bad = archive;
    bad.packManifestSchema = "other.manifest";
    require(!validate(bad, error), "alternate manifest schema must be rejected");

    bad = archive;
    bad.outputFileSha256 = "bad";
    require(!validate(bad, error), "malformed output hash must be rejected");

    bad = archive;
    bad.offlineDeterministic = false;
    require(!validate(bad, error), "non-deterministic/live mode must be rejected");

    bad = archive;
    bad.sourceRights[0].rightsStatus = static_cast<RightsStatus>(99);
    require(!validate(bad, error), "unknown rights enum value must be rejected");

    bad = archive;
    bad.replayStatus = ReplayStatus::ExactMatch;
    bad.hasMeasuredError = false;
    require(!validate(bad, error), "completed replay requires measured error");

    bad = archive;
    bad.hasMeasuredError = true;
    bad.measuredError = -1.0;
    require(!validate(bad, error), "negative replay error must be rejected");

    std::cout << "VentuSample archive evidence tests passed.\n";
    return EXIT_SUCCESS;
}
