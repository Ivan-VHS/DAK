#pragma once

#include <cstdint>
#include <string>

namespace ventu::evidence {

enum class SampleFormat : std::uint8_t {
    Pcm16 = 1,
    Pcm24 = 2,
    Float32 = 3
};

enum class MeasurementState : std::uint8_t {
    Measured = 1,
    Estimated = 2
};

struct SignalEvidence {
    std::string sourceSha256;
    std::uint32_t sampleRate{};
    std::uint16_t channels{};
    SampleFormat sampleFormat{SampleFormat::Float32};
    std::string channelLayout;
    std::uint64_t frameCount{};
    std::uint64_t windowStart{};
    std::uint64_t windowFrames{};
    std::string transformId;
    std::string normalization;
    MeasurementState measurementState{MeasurementState::Measured};
    double peak{};
    double rms{};
};

bool validate(const SignalEvidence& evidence, std::string& error);
std::string canonicalJson(const SignalEvidence& evidence, std::string& error);

} // namespace ventu::evidence
