#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu::audio {

enum class WavEncoding : std::uint8_t {
    PcmInteger,
    IeeeFloat
};

enum class WavProbeCode : std::uint8_t {
    None,
    Io,
    TooSmall,
    NotRiffWave,
    DeclaredSizeMismatch,
    ChunkLimitExceeded,
    MissingFormat,
    MissingData,
    DuplicateFormat,
    UnsupportedEncoding,
    InvalidChannels,
    InvalidSampleRate,
    InvalidBitDepth,
    InvalidBlockAlignment,
    InvalidDataAlignment,
    TruncatedChunk,
    Overflow,
    InvalidExtensibleFormat
};

struct WavDataSegment {
    std::uint64_t offset{};
    std::uint64_t size{};
    std::uint64_t frames{};
};

struct WavInfo {
    WavEncoding encoding{WavEncoding::PcmInteger};
    std::uint16_t formatTag{};
    std::uint16_t channels{};
    std::uint32_t sampleRate{};
    std::uint32_t byteRate{};
    std::uint16_t blockAlign{};
    std::uint16_t bitsPerSample{};
    std::uint64_t totalFrames{};
    std::uint64_t dataBytes{};
    std::uint64_t fileBytes{};
    double durationSeconds{};
    std::vector<WavDataSegment> segments;
};

struct WavProbeResult {
    WavProbeCode code{WavProbeCode::None};
    std::string message;
    WavInfo info;

    explicit operator bool() const noexcept { return code == WavProbeCode::None; }
};

struct WavProbeOptions {
    std::uint32_t maxChunks{4096u};
    std::uint64_t maxFileBytes{0xFFFFFFFFull + 8ull};
    bool requireExactRiffSize{true};
};

/* Parse RIFF/WAVE metadata without decoding or allocating the full audio file. */
WavProbeResult probeWav(
    const std::filesystem::path& path,
    const WavProbeOptions& options = {}
);

/* Convert a stable probe error code into a machine-readable token. */
const char* wavProbeCodeName(WavProbeCode code) noexcept;

} // namespace ventu::audio
