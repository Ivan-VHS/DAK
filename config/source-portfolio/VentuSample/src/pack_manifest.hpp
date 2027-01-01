#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ventu::pack {

inline constexpr std::string_view Schema = "ventusample.pack-manifest.v1";
inline constexpr std::size_t MaxAssets = 4096u;
inline constexpr std::size_t MaxMetadataBytes = 4u * 1024u * 1024u;

enum class AssetKind : std::uint8_t {
    Loop,
    Stem,
    OneShot,
    Midi,
    Preset,
    Documentation
};

enum class RightsStatus : std::uint8_t {
    Original,
    Licensed,
    PublicDomain,
    UserConfirmed,
    Unknown,
    Restricted
};

struct PackIdentity {
    std::string packId;
    std::string title;
    std::string creator;
    std::string version;
    std::uint64_t seed{};
    std::uint32_t sampleRate{44100u};
    std::uint16_t bpm{93u};
    std::uint8_t bars{4u};
};

struct RightsRecord {
    RightsStatus status{RightsStatus::Unknown};
    std::string licenseId;
    std::string sourceRef;
    std::string attribution;
    bool redistributionAllowed{false};
    bool derivativeAllowed{false};
};

struct AssetRecord {
    std::string assetId;
    std::string relativePath;
    AssetKind kind{AssetKind::Loop};
    std::string sha256;
    std::uint64_t byteSize{};
    std::uint64_t frames{};
    std::uint32_t sampleRate{};
    std::uint16_t channels{};
    std::uint8_t bitDepth{};
    std::uint64_t seed{};
    RightsRecord rights;
};

struct ValidationIssue {
    std::string code;
    std::string path;
    std::string message;
    std::string remediation;
};

struct ValidationReport {
    std::vector<ValidationIssue> errors;
    std::vector<ValidationIssue> warnings;

    bool valid() const noexcept { return errors.empty(); }
};

struct Manifest {
    PackIdentity identity;
    std::vector<AssetRecord> assets;
};

struct FileDigest {
    std::string sha256;
    std::uint64_t byteSize{};
};

bool validIdentifier(std::string_view value, std::size_t maxLength = 96u) noexcept;
bool validRelativePath(std::string_view value) noexcept;
bool validSha256(std::string_view value) noexcept;
std::string_view assetKindName(AssetKind kind) noexcept;
std::string_view rightsStatusName(RightsStatus status) noexcept;

bool sha256File(const std::filesystem::path& file, FileDigest& digest,
                std::string& error);
ValidationReport validate(const Manifest& manifest);
bool buildManifest(const std::filesystem::path& packRoot,
                   const PackIdentity& identity,
                   const std::vector<AssetRecord>& descriptors,
                   Manifest& result,
                   ValidationReport& report,
                   std::string& error);
std::string canonicalJson(const Manifest& manifest, std::string& error);
bool writeAtomically(const std::filesystem::path& destination,
                     std::string_view contents,
                     std::string& error);
bool writeManifest(const std::filesystem::path& packRoot,
                   const Manifest& manifest,
                   std::string& error);

} // namespace ventu::pack
