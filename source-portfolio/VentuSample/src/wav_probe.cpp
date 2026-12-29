#include "wav_probe.hpp"

#include <array>
#include <fstream>
#include <limits>
#include <system_error>
#include <utility>

namespace ventu::audio {
namespace {

constexpr std::uint32_t kRiffId = 0x46464952u;
constexpr std::uint32_t kWaveId = 0x45564157u;
constexpr std::uint32_t kFmtId = 0x20746D66u;
constexpr std::uint32_t kDataId = 0x61746164u;
constexpr std::uint16_t kPcm = 0x0001u;
constexpr std::uint16_t kIeeeFloat = 0x0003u;
constexpr std::uint16_t kExtensible = 0xFFFEu;
constexpr std::uint64_t kHeaderBytes = 12u;
constexpr std::uint64_t kChunkHeaderBytes = 8u;

std::uint16_t u16(const std::uint8_t* bytes) noexcept
{
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(bytes[0]) |
        (static_cast<std::uint16_t>(bytes[1]) << 8u)
    );
}

std::uint32_t u32(const std::uint8_t* bytes) noexcept
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8u) |
        (static_cast<std::uint32_t>(bytes[2]) << 16u) |
        (static_cast<std::uint32_t>(bytes[3]) << 24u);
}

bool readAt(std::ifstream& input, std::uint64_t offset,
            std::uint8_t* destination, std::size_t count)
{
    if (offset > static_cast<std::uint64_t>(
            std::numeric_limits<std::streamoff>::max())) return false;
    input.clear();
    input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    if (!input) return false;
    input.read(reinterpret_cast<char*>(destination),
               static_cast<std::streamsize>(count));
    return input.gcount() == static_cast<std::streamsize>(count);
}

WavProbeResult failure(WavProbeCode code, const char* message)
{
    WavProbeResult result;
    result.code = code;
    result.message = message;
    return result;
}

bool supportedPcmDepth(std::uint16_t bits) noexcept
{
    return bits == 8u || bits == 16u || bits == 24u || bits == 32u;
}

bool supportedFloatDepth(std::uint16_t bits) noexcept
{
    return bits == 32u || bits == 64u;
}

bool parseFormat(std::ifstream& input, std::uint64_t payload,
                 std::uint32_t chunkSize, WavInfo& info,
                 WavProbeResult& error)
{
    std::array<std::uint8_t, 40> bytes{};
    if (chunkSize < 16u) {
        error = failure(WavProbeCode::TruncatedChunk,
                         "fmt chunk is shorter than WAVEFORMAT fields");
        return false;
    }
    const std::size_t required = chunkSize >= 40u ? 40u : 16u;
    if (!readAt(input, payload, bytes.data(), required)) {
        error = failure(WavProbeCode::TruncatedChunk,
                         "fmt chunk could not be read completely");
        return false;
    }

    auto format = u16(bytes.data());
    const auto channels = u16(bytes.data() + 2u);
    const auto sampleRate = u32(bytes.data() + 4u);
    const auto byteRate = u32(bytes.data() + 8u);
    const auto blockAlign = u16(bytes.data() + 12u);
    const auto bits = u16(bytes.data() + 14u);

    if (format == kExtensible) {
        if (chunkSize < 40u || u16(bytes.data() + 16u) < 22u) {
            error = failure(WavProbeCode::InvalidExtensibleFormat,
                             "WAVE_FORMAT_EXTENSIBLE requires its 22-byte extension");
            return false;
        }
        constexpr std::array<std::uint8_t, 12> guidTail{
            0x00u, 0x00u, 0x10u, 0x00u, 0x80u, 0x00u,
            0x00u, 0xAAu, 0x00u, 0x38u, 0x9Bu, 0x71u
        };
        const auto subFormat = u32(bytes.data() + 24u);
        for (std::size_t index = 0u; index < guidTail.size(); ++index) {
            if (bytes[28u + index] != guidTail[index]) {
                error = failure(WavProbeCode::InvalidExtensibleFormat,
                                "extensible subformat GUID is not a PCM or IEEE float GUID");
                return false;
            }
        }
        if (subFormat != kPcm && subFormat != kIeeeFloat) {
            error = failure(WavProbeCode::UnsupportedEncoding,
                            "extensible WAV encoding is not PCM or IEEE float");
            return false;
        }
        const auto validBits = u16(bytes.data() + 18u);
        if (validBits != 0u && validBits > bits) {
            error = failure(WavProbeCode::InvalidBitDepth,
                            "valid bits exceed the container bit depth");
            return false;
        }
        format = static_cast<std::uint16_t>(subFormat);
    }

    if (format != kPcm && format != kIeeeFloat) {
        error = failure(WavProbeCode::UnsupportedEncoding,
                        "only integer PCM and IEEE float WAV files are supported");
        return false;
    }
    if (channels == 0u || channels > 32u) {
        error = failure(WavProbeCode::InvalidChannels,
                        "channel count must be between 1 and 32");
        return false;
    }
    if (sampleRate < 8000u || sampleRate > 384000u) {
        error = failure(WavProbeCode::InvalidSampleRate,
                        "sample rate must be between 8 kHz and 384 kHz");
        return false;
    }
    if ((format == kPcm && !supportedPcmDepth(bits)) ||
        (format == kIeeeFloat && !supportedFloatDepth(bits))) {
        error = failure(WavProbeCode::InvalidBitDepth,
                        "bit depth is unsupported for the selected WAV encoding");
        return false;
    }

    const auto bytesPerSample = static_cast<std::uint32_t>(bits / 8u);
    const auto expectedAlign = static_cast<std::uint32_t>(channels) * bytesPerSample;
    if (expectedAlign > std::numeric_limits<std::uint16_t>::max() ||
        blockAlign != expectedAlign) {
        error = failure(WavProbeCode::InvalidBlockAlignment,
                        "block alignment does not match channels and bit depth");
        return false;
    }
    const auto expectedByteRate =
        static_cast<std::uint64_t>(sampleRate) * expectedAlign;
    if (expectedByteRate > std::numeric_limits<std::uint32_t>::max() ||
        byteRate != expectedByteRate) {
        error = failure(WavProbeCode::InvalidBlockAlignment,
                        "byte rate does not match sample rate and block alignment");
        return false;
    }

    info.formatTag = format;
    info.encoding = format == kPcm ? WavEncoding::PcmInteger : WavEncoding::IeeeFloat;
    info.channels = channels;
    info.sampleRate = sampleRate;
    info.byteRate = byteRate;
    info.blockAlign = blockAlign;
    info.bitsPerSample = bits;
    return true;
}

} // namespace

WavProbeResult probeWav(
    const std::filesystem::path& path,
    const WavProbeOptions& options
)
{
    std::error_code filesystemError;
    const auto fileBytes = std::filesystem::file_size(path, filesystemError);
    if (filesystemError) {
        return failure(WavProbeCode::Io, "WAV file size cannot be read");
    }
    if (fileBytes < kHeaderBytes) {
        return failure(WavProbeCode::TooSmall, "file is shorter than a RIFF/WAVE header");
    }
    if (fileBytes > options.maxFileBytes) {
        return failure(WavProbeCode::DeclaredSizeMismatch,
                       "file exceeds configured probe size limit");
    }
    if (options.maxChunks == 0u) {
        return failure(WavProbeCode::ChunkLimitExceeded,
                       "chunk limit must be greater than zero");
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) return failure(WavProbeCode::Io, "WAV file cannot be opened");

    std::array<std::uint8_t, 12> header{};
    if (!readAt(input, 0u, header.data(), header.size())) {
        return failure(WavProbeCode::Io, "RIFF header read failed");
    }
    if (u32(header.data()) != kRiffId || u32(header.data() + 8u) != kWaveId) {
        return failure(WavProbeCode::NotRiffWave, "file does not contain RIFF/WAVE signatures");
    }

    const std::uint64_t riffEnd = static_cast<std::uint64_t>(u32(header.data() + 4u)) + 8u;
    if (riffEnd < kHeaderBytes || riffEnd > fileBytes ||
        (options.requireExactRiffSize && riffEnd != fileBytes)) {
        return failure(WavProbeCode::DeclaredSizeMismatch,
                       "RIFF declared size does not match the physical file size");
    }

    WavInfo info;
    info.fileBytes = fileBytes;
    bool haveFormat = false;
    std::uint32_t chunks = 0u;
    std::uint64_t cursor = kHeaderBytes;

    while (cursor < riffEnd) {
        if (++chunks > options.maxChunks) {
            return failure(WavProbeCode::ChunkLimitExceeded,
                           "WAV file exceeds the configured chunk count");
        }
        if (riffEnd - cursor < kChunkHeaderBytes) {
            return failure(WavProbeCode::TruncatedChunk,
                           "trailing bytes cannot form a complete chunk header");
        }
        std::array<std::uint8_t, 8> chunkHeader{};
        if (!readAt(input, cursor, chunkHeader.data(), chunkHeader.size())) {
            return failure(WavProbeCode::Io, "chunk header read failed");
        }

        const auto chunkId = u32(chunkHeader.data());
        const auto chunkSize = u32(chunkHeader.data() + 4u);
        const auto payload = cursor + kChunkHeaderBytes;
        const auto paddedSize = static_cast<std::uint64_t>(chunkSize) +
                                (chunkSize & 1u);
        if (paddedSize > riffEnd - payload) {
            return failure(WavProbeCode::TruncatedChunk,
                           "chunk payload extends beyond the declared RIFF size");
        }

        if (chunkId == kFmtId) {
            if (haveFormat) {
                return failure(WavProbeCode::DuplicateFormat,
                               "WAV contains more than one fmt chunk");
            }
            WavProbeResult error;
            if (!parseFormat(input, payload, chunkSize, info, error)) return error;
            haveFormat = true;
        } else if (chunkId == kDataId) {
            info.segments.push_back({payload, chunkSize, 0u});
        }

        cursor = payload + paddedSize;
    }

    if (!haveFormat) {
        return failure(WavProbeCode::MissingFormat, "WAV file has no fmt chunk");
    }
    if (info.segments.empty()) {
        return failure(WavProbeCode::MissingData, "WAV file has no data chunk");
    }
    if (info.segments.size() > options.maxChunks) {
        return failure(WavProbeCode::ChunkLimitExceeded,
                       "WAV contains too many data segments");
    }

    for (auto& segment : info.segments) {
        if (segment.size % info.blockAlign != 0u) {
            return failure(WavProbeCode::InvalidDataAlignment,
                           "data chunk size is not a whole number of audio frames");
        }
        segment.frames = segment.size / info.blockAlign;
        if (info.totalFrames > std::numeric_limits<std::uint64_t>::max() -
                                   segment.frames ||
            info.dataBytes > std::numeric_limits<std::uint64_t>::max() -
                                 segment.size) {
            return failure(WavProbeCode::Overflow,
                           "audio frame or data byte count overflowed");
        }
        info.totalFrames += segment.frames;
        info.dataBytes += segment.size;
    }
    info.durationSeconds = static_cast<double>(info.totalFrames) /
                           static_cast<double>(info.sampleRate);
    WavProbeResult result;
    result.info = std::move(info);
    return result;
}

const char* wavProbeCodeName(WavProbeCode code) noexcept
{
    switch (code) {
    case WavProbeCode::None: return "none";
    case WavProbeCode::Io: return "io";
    case WavProbeCode::TooSmall: return "too_small";
    case WavProbeCode::NotRiffWave: return "not_riff_wave";
    case WavProbeCode::DeclaredSizeMismatch: return "declared_size_mismatch";
    case WavProbeCode::ChunkLimitExceeded: return "chunk_limit_exceeded";
    case WavProbeCode::MissingFormat: return "missing_format";
    case WavProbeCode::MissingData: return "missing_data";
    case WavProbeCode::DuplicateFormat: return "duplicate_format";
    case WavProbeCode::UnsupportedEncoding: return "unsupported_encoding";
    case WavProbeCode::InvalidChannels: return "invalid_channels";
    case WavProbeCode::InvalidSampleRate: return "invalid_sample_rate";
    case WavProbeCode::InvalidBitDepth: return "invalid_bit_depth";
    case WavProbeCode::InvalidBlockAlignment: return "invalid_block_alignment";
    case WavProbeCode::InvalidDataAlignment: return "invalid_data_alignment";
    case WavProbeCode::TruncatedChunk: return "truncated_chunk";
    case WavProbeCode::Overflow: return "overflow";
    case WavProbeCode::InvalidExtensibleFormat: return "invalid_extensible_format";
    }
    return "unknown";
}

} // namespace ventu::audio
