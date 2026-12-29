#ifdef NDEBUG
#undef NDEBUG
#endif

#include "pack_manifest.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

using namespace ventu::pack;

PackIdentity identity()
{
    return {"heavyweight-east-coast", "Heavyweight East Coast", "VentuSample",
            "1.0.0", 2500u, 44100u, 93u, 4u};
}

AssetRecord loopAsset()
{
    AssetRecord item;
    item.assetId = "loop.main";
    item.relativePath = "audio/main.wav";
    item.kind = AssetKind::Loop;
    item.sha256 = std::string(64u, 'a');
    item.byteSize = 128u;
    item.frames = 176400u;
    item.sampleRate = 44100u;
    item.channels = 2u;
    item.bitDepth = 24u;
    item.seed = 2500u;
    item.rights.status = RightsStatus::Original;
    item.rights.sourceRef = "session://original-capture";
    item.rights.attribution = "Created in VentuSample";
    item.rights.redistributionAllowed = true;
    item.rights.derivativeAllowed = true;
    return item;
}

std::filesystem::path temporaryDirectory()
{
    auto path = std::filesystem::temp_directory_path() / "ventusample-pack-contracts";
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path / "audio", error);
    assert(!error);
    return path;
}

} // namespace

int main()
{
    assert(validIdentifier("loop.main"));
    assert(!validIdentifier("../escape"));
    assert(validRelativePath("audio/loop.wav"));
    assert(!validRelativePath("../outside.wav"));
    assert(!validRelativePath("/absolute.wav"));
    assert(!validRelativePath("audio//loop.wav"));
    assert(validSha256(std::string(64u, 'a')));
    assert(!validSha256("not-a-digest"));

    const auto root = temporaryDirectory();
    const auto audio = root / "audio" / "main.wav";
    {
        std::ofstream output(audio, std::ios::binary);
        output << "abc";
    }

    FileDigest digest;
    std::string error;
    assert(sha256File(audio, digest, error));
    assert(digest.byteSize == 3u);
    assert(digest.sha256 ==
           "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    Manifest manifest;
    ValidationReport report;
    const std::vector<AssetRecord> descriptors{loopAsset()};
    assert(buildManifest(root, identity(), descriptors, manifest, report, error));
    assert(report.valid());
    assert(manifest.assets.size() == 1u);
    assert(manifest.assets.front().byteSize == 3u);
    assert(manifest.assets.front().sha256 == digest.sha256);

    const auto json1 = canonicalJson(manifest, error);
    const auto json2 = canonicalJson(manifest, error);
    assert(!json1.empty());
    assert(json1 == json2);
    assert(json1.find("\"schema\": \"ventusample.pack-manifest.v1\"") != std::string::npos);
    assert(json1.find("\"sha256\": \"ba7816bf") != std::string::npos);
    assert(writeManifest(root, manifest, error));
    assert(std::filesystem::is_regular_file(root / "ventusample.pack.json"));

    auto invalid = manifest;
    invalid.assets.front().relativePath = "../escape.wav";
    assert(!validate(invalid).valid());
    assert(canonicalJson(invalid, error).empty());

    auto restricted = manifest;
    restricted.assets.front().rights.status = RightsStatus::Restricted;
    const auto restrictedReport = validate(restricted);
    assert(restrictedReport.valid());
    assert(!restrictedReport.warnings.empty());

    auto duplicate = manifest;
    duplicate.assets.push_back(duplicate.assets.front());
    assert(!validate(duplicate).valid());

    AssetRecord licensed = loopAsset();
    licensed.rights.status = RightsStatus::Licensed;
    licensed.rights.licenseId.clear();
    Manifest invalidLicense{identity(), {licensed}};
    assert(!validate(invalidLicense).valid());

    std::string outsideError;
    Manifest outsideManifest;
    ValidationReport outsideReport;
    auto outside = loopAsset();
    outside.relativePath = "../outside.wav";
    assert(!buildManifest(root, identity(), {outside}, outsideManifest,
                          outsideReport, outsideError));

    std::filesystem::remove_all(root);
    std::cout << "VentuSample pack manifest contracts passed.\n";
    return 0;
}
