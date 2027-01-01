#include "pack_manifest.hpp"

#include <algorithm>
#include <atomic>
#include <array>
#include <chrono>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <system_error>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace ventu::pack {
namespace {

constexpr std::array<std::uint32_t, 64> K{
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};

std::uint32_t rotateRight(std::uint32_t value, unsigned count) noexcept
{
    return (value >> count) | (value << (32u - count));
}

class Sha256 {
public:
    void update(const std::uint8_t* bytes, std::size_t size)
    {
        totalBytes_ += static_cast<std::uint64_t>(size);
        while (size > 0u) {
            const auto amount = std::min(size, block_.size() - used_);
            std::copy_n(bytes, amount, block_.begin() + static_cast<std::ptrdiff_t>(used_));
            bytes += amount;
            size -= amount;
            used_ += amount;
            if (used_ == block_.size()) {
                transform(block_.data());
                used_ = 0u;
            }
        }
    }

    std::string finish()
    {
        const auto bitLength = totalBytes_ * 8u;
        block_[used_++] = 0x80u;
        if (used_ > 56u) {
            std::fill(block_.begin() + static_cast<std::ptrdiff_t>(used_), block_.end(), 0u);
            transform(block_.data());
            used_ = 0u;
        }
        std::fill(block_.begin() + static_cast<std::ptrdiff_t>(used_), block_.begin() + 56, 0u);
        for (unsigned index = 0u; index < 8u; ++index) {
            block_[63u - index] = static_cast<std::uint8_t>(bitLength >> (index * 8u));
        }
        transform(block_.data());
        std::ostringstream output;
        output << std::hex << std::setfill('0');
        for (const auto value : state_) output << std::setw(8) << value;
        return output.str();
    }

private:
    void transform(const std::uint8_t* block)
    {
        std::array<std::uint32_t, 64> words{};
        for (unsigned index = 0u; index < 16u; ++index) {
            const auto offset = index * 4u;
            words[index] = (static_cast<std::uint32_t>(block[offset]) << 24u) |
                (static_cast<std::uint32_t>(block[offset + 1u]) << 16u) |
                (static_cast<std::uint32_t>(block[offset + 2u]) << 8u) |
                static_cast<std::uint32_t>(block[offset + 3u]);
        }
        for (unsigned index = 16u; index < 64u; ++index) {
            const auto s0 = rotateRight(words[index - 15u], 7u) ^
                rotateRight(words[index - 15u], 18u) ^ (words[index - 15u] >> 3u);
            const auto s1 = rotateRight(words[index - 2u], 17u) ^
                rotateRight(words[index - 2u], 19u) ^ (words[index - 2u] >> 10u);
            words[index] = words[index - 16u] + s0 + words[index - 7u] + s1;
        }

        auto a = state_[0]; auto b = state_[1]; auto c = state_[2]; auto d = state_[3];
        auto e = state_[4]; auto f = state_[5]; auto g = state_[6]; auto h = state_[7];
        for (unsigned index = 0u; index < 64u; ++index) {
            const auto s1 = rotateRight(e, 6u) ^ rotateRight(e, 11u) ^ rotateRight(e, 25u);
            const auto choice = (e & f) ^ (~e & g);
            const auto temp1 = h + s1 + choice + K[index] + words[index];
            const auto s0 = rotateRight(a, 2u) ^ rotateRight(a, 13u) ^ rotateRight(a, 22u);
            const auto majority = (a & b) ^ (a & c) ^ (b & c);
            const auto temp2 = s0 + majority;
            h = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        state_[0] += a; state_[1] += b; state_[2] += c; state_[3] += d;
        state_[4] += e; state_[5] += f; state_[6] += g; state_[7] += h;
    }

    std::array<std::uint32_t, 8> state_{
        0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u
    };
    std::array<std::uint8_t, 64> block_{};
    std::size_t used_{};
    std::uint64_t totalBytes_{};
};

std::string escapeJson(std::string_view value)
{
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (ch < 0x20u) {
                out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                    << static_cast<unsigned>(ch) << std::dec;
            } else {
                out << static_cast<char>(ch);
            }
        }
    }
    return out.str();
}

void appendIssue(std::vector<ValidationIssue>& issues, std::string code,
                 std::string path, std::string message, std::string remediation)
{
    issues.push_back({std::move(code), std::move(path), std::move(message),
                      std::move(remediation)});
}

bool safeJoin(const std::filesystem::path& root, std::string_view relative,
              std::filesystem::path& resolved, std::string& error)
{
    if (!validRelativePath(relative)) {
        error = "asset path is not a safe relative path";
        return false;
    }
    std::error_code ec;
    const auto canonicalRoot = std::filesystem::weakly_canonical(root, ec);
    if (ec) {
        error = "pack root cannot be resolved: " + ec.message();
        return false;
    }
    const auto candidate = std::filesystem::weakly_canonical(
        canonicalRoot / std::filesystem::path(relative), ec);
    if (ec) {
        error = "asset path cannot be resolved: " + ec.message();
        return false;
    }
    auto rootIt = canonicalRoot.begin();
    auto candidateIt = candidate.begin();
    for (; rootIt != canonicalRoot.end(); ++rootIt, ++candidateIt) {
        if (candidateIt == candidate.end() || *rootIt != *candidateIt) {
            error = "asset resolves outside the pack root";
            return false;
        }
    }
    resolved = candidate;
    return true;
}

std::string jsonBool(bool value)
{
    return value ? "true" : "false";
}

} // namespace

bool validIdentifier(std::string_view value, std::size_t maxLength) noexcept
{
    if (value.empty() || value.size() > maxLength) return false;
    if (!std::isalnum(static_cast<unsigned char>(value.front()))) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char ch) {
        return std::isalnum(ch) || ch == '.' || ch == '_' || ch == '-';
    });
}

bool validRelativePath(std::string_view value) noexcept
{
    if (value.empty() || value.size() > 1024u || value.front() == '/' ||
        value.find('\\') != std::string_view::npos ||
        value.find(':') != std::string_view::npos) return false;
    std::size_t start = 0u;
    while (start < value.size()) {
        const auto end = value.find('/', start);
        const auto part = value.substr(start, end == std::string_view::npos
            ? value.size() - start : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (std::any_of(part.begin(), part.end(), [](unsigned char ch) {
                return ch < 0x20u;
            })) return false;
        if (end == std::string_view::npos) break;
        start = end + 1u;
    }
    return true;
}

bool validSha256(std::string_view value) noexcept
{
    return value.size() == 64u && std::all_of(value.begin(), value.end(),
        [](unsigned char ch) { return std::isxdigit(ch) != 0; });
}

std::string_view assetKindName(AssetKind kind) noexcept
{
    switch (kind) {
    case AssetKind::Loop: return "loop";
    case AssetKind::Stem: return "stem";
    case AssetKind::OneShot: return "one_shot";
    case AssetKind::Midi: return "midi";
    case AssetKind::Preset: return "preset";
    case AssetKind::Documentation: return "documentation";
    }
    return "unknown";
}

std::string_view rightsStatusName(RightsStatus status) noexcept
{
    switch (status) {
    case RightsStatus::Original: return "original";
    case RightsStatus::Licensed: return "licensed";
    case RightsStatus::PublicDomain: return "public_domain";
    case RightsStatus::UserConfirmed: return "user_confirmed";
    case RightsStatus::Unknown: return "unknown";
    case RightsStatus::Restricted: return "restricted";
    }
    return "unknown";
}

bool sha256File(const std::filesystem::path& file, FileDigest& digest, std::string& error)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec) || ec) {
        error = "asset is not a readable regular file";
        return false;
    }
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        error = "asset could not be opened";
        return false;
    }
    Sha256 hash;
    std::array<std::uint8_t, 64u * 1024u> buffer{};
    std::uint64_t bytes = 0u;
    while (input) {
        input.read(reinterpret_cast<char*>(buffer.data()),
                   static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count > 0) {
            const auto amount = static_cast<std::size_t>(count);
            hash.update(buffer.data(), amount);
            if (bytes > std::numeric_limits<std::uint64_t>::max() - amount) {
                error = "asset size counter overflow";
                return false;
            }
            bytes += static_cast<std::uint64_t>(amount);
        }
    }
    if (!input.eof()) {
        error = "asset read failed before end of file";
        return false;
    }
    digest.sha256 = hash.finish();
    digest.byteSize = bytes;
    return true;
}

ValidationReport validate(const Manifest& manifest)
{
    ValidationReport report;
    const auto& id = manifest.identity;
    if (!validIdentifier(id.packId))
        appendIssue(report.errors, "VSP-0001", "identity.pack_id",
                    "pack id is not a safe identifier", "Use letters, digits, dot, underscore or hyphen.");
    if (id.title.empty() || id.title.size() > 240u)
        appendIssue(report.errors, "VSP-0002", "identity.title",
                    "pack title must contain 1..240 bytes", "Provide a concise, non-empty title.");
    if (id.creator.empty() || id.creator.size() > 160u)
        appendIssue(report.errors, "VSP-0003", "identity.creator",
                    "creator must contain 1..160 bytes", "Provide the creator or rights holder.");
    if (!validIdentifier(id.version, 48u))
        appendIssue(report.errors, "VSP-0004", "identity.version",
                    "version must be a stable identifier", "Use a version such as 1.0.0.");
    if (id.sampleRate < 8000u || id.sampleRate > 384000u)
        appendIssue(report.errors, "VSP-0005", "identity.sample_rate",
                    "sample rate is outside the supported range", "Use a rate from 8 kHz to 384 kHz.");
    if (id.bpm < 20u || id.bpm > 400u)
        appendIssue(report.errors, "VSP-0006", "identity.bpm",
                    "tempo is outside the supported range", "Use a tempo from 20 to 400 BPM.");
    if (id.bars == 0u || id.bars > 64u)
        appendIssue(report.errors, "VSP-0007", "identity.bars",
                    "bar count is outside the supported range", "Use 1..64 bars.");
    if (manifest.assets.size() > MaxAssets)
        appendIssue(report.errors, "VSP-0008", "assets",
                    "asset count exceeds the manifest safety limit", "Split the content into smaller packs.");
    if (id.sampleRate == 0u)
        appendIssue(report.errors, "VSP-0009", "identity.sample_rate",
                    "pack sample rate cannot be zero", "Choose a supported non-zero sample rate.");

    std::set<std::string> identifiers;
    std::set<std::string> paths;
    for (std::size_t index = 0u; index < manifest.assets.size(); ++index) {
        const auto& item = manifest.assets[index];
        const auto base = "assets[" + std::to_string(index) + "]";
        if (static_cast<unsigned>(item.kind) >
            static_cast<unsigned>(AssetKind::Documentation))
            appendIssue(report.errors, "VSP-0024", base + ".kind",
                        "asset kind is outside the supported enum range",
                        "Use one of the declared AssetKind values.");
        if (static_cast<unsigned>(item.rights.status) >
            static_cast<unsigned>(RightsStatus::Restricted))
            appendIssue(report.errors, "VSP-0025", base + ".rights.status",
                        "rights status is outside the supported enum range",
                        "Use one of the declared RightsStatus values.");
        if (!validIdentifier(item.assetId))
            appendIssue(report.errors, "VSP-0010", base + ".asset_id",
                        "asset id is invalid", "Use a unique stable asset identifier.");
        else if (!identifiers.insert(item.assetId).second)
            appendIssue(report.errors, "VSP-0011", base + ".asset_id",
                        "asset id is duplicated", "Assign every asset a unique identifier.");
        if (!validRelativePath(item.relativePath))
            appendIssue(report.errors, "VSP-0012", base + ".path",
                        "asset path is unsafe or not relative", "Use a normalized pack-relative path.");
        else if (!paths.insert(item.relativePath).second)
            appendIssue(report.errors, "VSP-0013", base + ".path",
                        "asset path is duplicated", "Store each physical asset at one unique path.");
        if (!validSha256(item.sha256))
            appendIssue(report.errors, "VSP-0014", base + ".sha256",
                        "asset digest is not a SHA-256 hexadecimal value", "Compute SHA-256 from the asset bytes.");
        if (item.byteSize == 0u)
            appendIssue(report.errors, "VSP-0015", base + ".size",
                        "zero-byte assets are not allowed", "Remove empty files or regenerate the asset.");
        if (item.sampleRate != 0u &&
            (item.sampleRate < 8000u || item.sampleRate > 384000u))
            appendIssue(report.errors, "VSP-0016", base + ".sample_rate",
                        "asset sample rate is outside the supported range", "Use a valid audio sample rate.");
        if (item.channels > 32u)
            appendIssue(report.errors, "VSP-0017", base + ".channels",
                        "asset has too many channels", "Limit an audio asset to 32 channels.");
        if (item.kind == AssetKind::Loop || item.kind == AssetKind::Stem ||
            item.kind == AssetKind::OneShot) {
            if (item.frames == 0u || item.sampleRate == 0u || item.channels == 0u)
                appendIssue(report.errors, "VSP-0018", base + ".audio",
                            "audio assets require frames, sample rate and channels",
                            "Populate audio metadata from the decoded stream.");
        }
        if (item.rights.status == RightsStatus::Unknown ||
            item.rights.status == RightsStatus::Restricted) {
            appendIssue(report.warnings, "VSP-0020", base + ".rights",
                        "asset rights are unknown or restricted",
                        "Do not redistribute this asset until rights are resolved.");
        }
        if (item.rights.status == RightsStatus::Licensed &&
            item.rights.licenseId.empty())
            appendIssue(report.errors, "VSP-0021", base + ".rights.license_id",
                        "licensed asset has no license identifier",
                        "Record the license identifier and applicable attribution.");
        if (item.rights.status == RightsStatus::PublicDomain &&
            item.rights.sourceRef.empty())
            appendIssue(report.warnings, "VSP-0022", base + ".rights.source",
                        "public-domain status has no provenance reference",
                        "Record a source or rights determination reference.");
        if (item.rights.redistributionAllowed && item.rights.status == RightsStatus::Unknown)
            appendIssue(report.errors, "VSP-0023", base + ".rights.redistribution",
                        "redistribution cannot be enabled for unknown rights",
                        "Resolve ownership or license terms before distribution.");
    }
    return report;
}

bool buildManifest(const std::filesystem::path& packRoot,
                   const PackIdentity& identity,
                   const std::vector<AssetRecord>& descriptors,
                   Manifest& result,
                   ValidationReport& report,
                   std::string& error)
{
    if (descriptors.size() > MaxAssets) {
        error = "asset descriptor count exceeds the pack limit";
        return false;
    }
    Manifest candidate;
    candidate.identity = identity;
    candidate.assets.reserve(descriptors.size());
    for (const auto& descriptor : descriptors) {
        std::filesystem::path resolved;
        if (!safeJoin(packRoot, descriptor.relativePath, resolved, error)) return false;
        FileDigest digest;
        if (!sha256File(resolved, digest, error)) return false;
        auto checked = descriptor;
        checked.sha256 = digest.sha256;
        checked.byteSize = digest.byteSize;
        candidate.assets.push_back(std::move(checked));
    }
    report = validate(candidate);
    if (!report.valid()) {
        error = "manifest validation failed with " + std::to_string(report.errors.size()) + " error(s)";
        return false;
    }
    result = std::move(candidate);
    return true;
}

std::string canonicalJson(const Manifest& manifest, std::string& error)
{
    const auto report = validate(manifest);
    if (!report.valid()) {
        error = "refusing to serialize an invalid pack manifest";
        return {};
    }
    std::ostringstream out;
    const auto& identity = manifest.identity;
    out << "{\n"
        << "  \"schema\": \"" << Schema << "\",\n"
        << "  \"identity\": {\n"
        << "    \"pack_id\": \"" << escapeJson(identity.packId) << "\",\n"
        << "    \"title\": \"" << escapeJson(identity.title) << "\",\n"
        << "    \"creator\": \"" << escapeJson(identity.creator) << "\",\n"
        << "    \"version\": \"" << escapeJson(identity.version) << "\",\n"
        << "    \"seed\": " << identity.seed << ",\n"
        << "    \"sample_rate\": " << identity.sampleRate << ",\n"
        << "    \"bpm\": " << identity.bpm << ",\n"
        << "    \"bars\": " << static_cast<unsigned>(identity.bars) << "\n"
        << "  },\n"
        << "  \"assets\": [";
    for (std::size_t index = 0u; index < manifest.assets.size(); ++index) {
        const auto& item = manifest.assets[index];
        out << (index == 0u ? "\n" : ",\n")
            << "    {\n"
            << "      \"asset_id\": \"" << escapeJson(item.assetId) << "\",\n"
            << "      \"path\": \"" << escapeJson(item.relativePath) << "\",\n"
            << "      \"kind\": \"" << assetKindName(item.kind) << "\",\n"
            << "      \"sha256\": \"" << item.sha256 << "\",\n"
            << "      \"size\": " << item.byteSize << ",\n"
            << "      \"frames\": " << item.frames << ",\n"
            << "      \"sample_rate\": " << item.sampleRate << ",\n"
            << "      \"channels\": " << item.channels << ",\n"
            << "      \"bit_depth\": " << static_cast<unsigned>(item.bitDepth) << ",\n"
            << "      \"seed\": " << item.seed << ",\n"
            << "      \"rights\": {\n"
            << "        \"status\": \"" << rightsStatusName(item.rights.status) << "\",\n"
            << "        \"license_id\": \"" << escapeJson(item.rights.licenseId) << "\",\n"
            << "        \"source_ref\": \"" << escapeJson(item.rights.sourceRef) << "\",\n"
            << "        \"attribution\": \"" << escapeJson(item.rights.attribution) << "\",\n"
            << "        \"redistribution_allowed\": " << jsonBool(item.rights.redistributionAllowed) << ",\n"
            << "        \"derivative_allowed\": " << jsonBool(item.rights.derivativeAllowed) << "\n"
            << "      }\n"
            << "    }";
    }
    if (!manifest.assets.empty()) out << "\n  ";
    out << "]\n}\n";
    const auto serialized = out.str();
    if (serialized.size() > MaxMetadataBytes) {
        error = "serialized manifest exceeds the metadata size limit";
        return {};
    }
    error.clear();
    return serialized;
}

bool writeAtomically(const std::filesystem::path& destination,
                     std::string_view contents,
                     std::string& error)
{
    static std::atomic<std::uint64_t> nextTemporaryId{1u};
    std::error_code ec;
    const auto parent = destination.has_parent_path()
        ? destination.parent_path() : std::filesystem::current_path(ec);
    if (ec || !std::filesystem::is_directory(parent, ec) || ec) {
        error = "manifest destination directory does not exist";
        return false;
    }
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto serial = nextTemporaryId.fetch_add(1u, std::memory_order_relaxed);
    auto temporary = destination;
    temporary += ".tmp-" + std::to_string(stamp) + "-" + std::to_string(serial);
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            error = "cannot open temporary manifest file";
            return false;
        }
        output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        output.flush();
        if (!output) {
            output.close();
            std::filesystem::remove(temporary, ec);
            error = "failed to flush temporary manifest file";
            return false;
        }
        output.close();
        if (!output) {
            std::filesystem::remove(temporary, ec);
            error = "failed to close temporary manifest file";
            return false;
        }
    }
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), destination.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const auto code = GetLastError();
        std::filesystem::remove(temporary, ec);
        error = "atomic manifest replacement failed with Win32 error " +
                std::to_string(static_cast<unsigned long>(code));
        return false;
    }
#else
    std::filesystem::rename(temporary, destination, ec);
    if (ec) {
        const auto renameError = ec.message();
        std::error_code cleanupError;
        std::filesystem::remove(temporary, cleanupError);
        error = "atomic manifest rename failed: " + renameError;
        return false;
    }
#endif
    error.clear();
    return true;
}

bool writeManifest(const std::filesystem::path& packRoot,
                   const Manifest& manifest,
                   std::string& error)
{
    const auto report = validate(manifest);
    if (!report.valid()) {
        error = "refusing to write an invalid manifest";
        return false;
    }
    const auto json = canonicalJson(manifest, error);
    if (json.empty()) return false;
    return writeAtomically(packRoot / "ventusample.pack.json", json, error);
}

} // namespace ventu::pack
