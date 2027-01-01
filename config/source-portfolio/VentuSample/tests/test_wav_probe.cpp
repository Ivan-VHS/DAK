#ifdef NDEBUG
#undef NDEBUG
#endif

#include "wav_probe.hpp"

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

using ventu::audio::WavProbeCode;
using ventu::audio::WavProbeOptions;

void put16(std::vector<std::uint8_t>& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8u));
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8u));
    out.push_back(static_cast<std::uint8_t>(value >> 16u));
    out.push_back(static_cast<std::uint8_t>(value >> 24u));
}

void patch32(std::vector<std::uint8_t>& out, std::size_t offset, std::uint32_t value)
{
    for (unsigned index = 0u; index < 4u; ++index) {
        out[offset + index] = static_cast<std::uint8_t>(value >> (index * 8u));
    }
}

void appendId(std::vector<std::uint8_t>& out, const char* id)
{
    for (unsigned index = 0u; index < 4u; ++index) {
        out.push_back(static_cast<std::uint8_t>(id[index]));
    }
}

void appendChunk(std::vector<std::uint8_t>& out, const char* id,
                 const std::vector<std::uint8_t>& payload)
{
    appendId(out, id);
    put32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    if ((payload.size() & 1u) != 0u) out.push_back(0u);
}

std::vector<std::uint8_t> makeFormat(
    std::uint16_t format,
    std::uint16_t channels,
    std::uint32_t sampleRate,
    std::uint16_t bits,
    bool extensible = false
)
{
    std::vector<std::uint8_t> fmt;
    const auto effectiveFormat = extensible ? 0xFFFEu : format;
    const auto align = static_cast<std::uint16_t>(channels * (bits / 8u));
    put16(fmt, static_cast<std::uint16_t>(effectiveFormat));
    put16(fmt, channels);
    put32(fmt, sampleRate);
    put32(fmt, sampleRate * align);
    put16(fmt, align);
    put16(fmt, bits);
    if (extensible) {
        put16(fmt, 22u);
        put16(fmt, bits);
        put32(fmt, channels == 1u ? 4u : 3u);
        put32(fmt, format);
        put16(fmt, 0u);
        put16(fmt, 0x0010u);
        const std::uint8_t tail[] = {
            0x80u, 0x00u, 0x00u, 0xAAu, 0x00u, 0x38u,
            0x9Bu, 0x71u
        };
        fmt.insert(fmt.end(), std::begin(tail), std::end(tail));
    }
    return fmt;
}

std::vector<std::uint8_t> makeWav(
    std::uint16_t format = 1u,
    std::uint16_t channels = 2u,
    std::uint32_t sampleRate = 44100u,
    std::uint16_t bits = 16u,
    std::size_t frames = 8u,
    bool dataFirst = false,
    bool extensible = false
)
{
    std::vector<std::uint8_t> out;
    appendId(out, "RIFF");
    put32(out, 0u);
    appendId(out, "WAVE");
    const auto fmt = makeFormat(format, channels, sampleRate, bits, extensible);
    const auto align = static_cast<std::size_t>(channels) * (bits / 8u);
    std::vector<std::uint8_t> audio(frames * align, 0x33u);
    if (dataFirst) {
        appendChunk(out, "data", audio);
        appendChunk(out, "JUNK", {0xAAu});
        appendChunk(out, "fmt ", fmt);
    } else {
        appendChunk(out, "fmt ", fmt);
        appendChunk(out, "data", audio);
    }
    patch32(out, 4u, static_cast<std::uint32_t>(out.size() - 8u));
    return out;
}

std::filesystem::path writeFixture(const std::vector<std::uint8_t>& bytes,
                                   const std::string& name)
{
    const auto directory = std::filesystem::temp_directory_path() /
                           "ventusample-wav-probe-contracts";
    std::filesystem::create_directories(directory);
    const auto path = directory / name;
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    assert(output);
    output.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    output.close();
    assert(output);
    return path;
}

} // namespace

int main()
{
    using ventu::audio::probeWav;
    const auto valid = makeWav();
    const auto path = writeFixture(valid, "valid.wav");
    auto result = probeWav(path);
    assert(result);
    assert(result.info.encoding == ventu::audio::WavEncoding::PcmInteger);
    assert(result.info.channels == 2u);
    assert(result.info.sampleRate == 44100u);
    assert(result.info.bitsPerSample == 16u);
    assert(result.info.blockAlign == 4u);
    assert(result.info.totalFrames == 8u);
    assert(result.info.dataBytes == 32u);
    assert(result.info.durationSeconds > 0.00018);
    assert(result.info.segments.size() == 1u);

    const auto floatPath = writeFixture(makeWav(3u, 1u, 48000u, 32u, 10u),
                                        "float.wav");
    result = probeWav(floatPath);
    assert(result);
    assert(result.info.encoding == ventu::audio::WavEncoding::IeeeFloat);
    assert(result.info.bitsPerSample == 32u);
    assert(result.info.channels == 1u);
    assert(result.info.totalFrames == 10u);

    const auto extensiblePath = writeFixture(
        makeWav(1u, 2u, 96000u, 24u, 12u, false, true), "extensible.wav");
    result = probeWav(extensiblePath);
    assert(result);
    assert(result.info.formatTag == 1u);
    assert(result.info.bitsPerSample == 24u);
    assert(result.info.totalFrames == 12u);

    const auto reorderedPath = writeFixture(
        makeWav(1u, 2u, 44100u, 16u, 8u, true), "reordered.wav");
    result = probeWav(reorderedPath);
    assert(result);
    assert(result.info.segments.size() == 1u);

    const auto badSignature = writeFixture({0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u,
                                             8u, 9u, 10u, 11u}, "bad-signature.wav");
    assert(probeWav(badSignature).code == WavProbeCode::NotRiffWave);

    const auto tooSmall = writeFixture({1u, 2u, 3u}, "small.wav");
    assert(probeWav(tooSmall).code == WavProbeCode::TooSmall);

    auto badAlignment = makeWav();
    // data payload length is changed by one while keeping the RIFF envelope valid.
    badAlignment.insert(badAlignment.end() - 1, 0x44u);
    patch32(badAlignment, 4u, static_cast<std::uint32_t>(badAlignment.size() - 8u));
    // The data chunk size is stored at the second chunk header.
    patch32(badAlignment, 40u, 33u);
    const auto badAlignmentPath = writeFixture(badAlignment, "bad-data-align.wav");
    assert(probeWav(badAlignmentPath).code == WavProbeCode::InvalidDataAlignment);

    auto unsupported = makeWav(6u, 2u, 44100u, 16u);
    const auto unsupportedPath = writeFixture(unsupported, "unsupported.wav");
    assert(probeWav(unsupportedPath).code == WavProbeCode::UnsupportedEncoding);

    auto noData = makeWav();
    // Rewrite the data chunk identifier so the only payload is an unknown chunk.
    noData[36u] = 'J'; noData[37u] = 'U'; noData[38u] = 'N'; noData[39u] = 'K';
    const auto noDataPath = writeFixture(noData, "no-data.wav");
    assert(probeWav(noDataPath).code == WavProbeCode::MissingData);

    WavProbeOptions strictChunks;
    strictChunks.maxChunks = 1u;
    const auto tooManyChunksPath = writeFixture(
        makeWav(1u, 2u, 44100u, 16u, 8u, true), "many-chunks.wav");
    assert(probeWav(tooManyChunksPath, strictChunks).code ==
           WavProbeCode::ChunkLimitExceeded);

    WavProbeOptions sizeLimited;
    sizeLimited.maxFileBytes = 16u;
    assert(probeWav(path, sizeLimited).code ==
           WavProbeCode::DeclaredSizeMismatch);

    assert(std::string(ventu::audio::wavProbeCodeName(WavProbeCode::MissingFormat)) ==
           "missing_format");
    std::filesystem::remove_all(path.parent_path());
    std::cout << "VentuSample WAV probe contracts passed.\n";
    return 0;
}
