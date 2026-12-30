#include "audio_evidence.hpp"

#include <cmath>
#include <iomanip>
#include <regex>
#include <sstream>

namespace ventu::evidence {
namespace {

bool token(const std::string& value, std::size_t limit) {
    static const std::regex pattern("^[A-Za-z0-9][A-Za-z0-9._-]*$");
    return !value.empty() && value.size() <= limit &&
           std::regex_match(value, pattern);
}

bool digest(const std::string& value) {
    if (value.size() != 64u) return false;
    for (const char ch : value) {
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) return false;
    }
    return true;
}

const char* sampleFormatName(SampleFormat value) {
    switch (value) {
        case SampleFormat::Pcm16: return "pcm16";
        case SampleFormat::Pcm24: return "pcm24";
        case SampleFormat::Float32: return "float32";
        default: return nullptr;
    }
}

const char* measurementStateName(MeasurementState value) {
    switch (value) {
        case MeasurementState::Measured: return "measured";
        case MeasurementState::Estimated: return "estimated";
        default: return nullptr;
    }
}

} // namespace

bool validate(const SignalEvidence& evidence, std::string& error) {
    error.clear();
    if (!digest(evidence.sourceSha256)) {
        error = "source SHA-256 must contain exactly 64 hexadecimal characters.";
        return false;
    }
    if (evidence.sampleRate < 8000u || evidence.sampleRate > 192000u) {
        error = "sample rate must be within 8000..192000 Hz.";
        return false;
    }
    if (evidence.channels == 0u || evidence.channels > 8u) {
        error = "channel count must be within 1..8.";
        return false;
    }
    if (sampleFormatName(evidence.sampleFormat) == nullptr) {
        error = "unsupported source sample format.";
        return false;
    }
    if (!token(evidence.channelLayout, 32u)) {
        error = "channel layout must be a bounded identifier.";
        return false;
    }
    if (evidence.frameCount == 0u || evidence.frameCount > (1ull << 48u)) {
        error = "frame count is outside the supported evidence range.";
        return false;
    }
    if (evidence.windowFrames == 0u || evidence.windowStart > evidence.frameCount ||
        evidence.windowFrames > evidence.frameCount - evidence.windowStart) {
        error = "analysis window must fit inside the source frame range.";
        return false;
    }
    if (!token(evidence.transformId, 64u) || !token(evidence.normalization, 32u)) {
        error = "transform and normalization identifiers must be bounded tokens.";
        return false;
    }
    if (measurementStateName(evidence.measurementState) == nullptr) {
        error = "measurement state is unsupported.";
        return false;
    }
    if (!std::isfinite(evidence.peak) || !std::isfinite(evidence.rms) ||
        evidence.peak < 0.0 || evidence.peak > 1.0 ||
        evidence.rms < 0.0 || evidence.rms > 1.0 ||
        evidence.rms > evidence.peak) {
        error = "peak and RMS must be finite normalized amplitudes with RMS <= peak.";
        return false;
    }
    if (evidence.channels == 1u && evidence.channelLayout != "mono") {
        error = "single-channel evidence must use the mono layout.";
        return false;
    }
    if (evidence.channels == 2u && evidence.channelLayout != "stereo") {
        error = "two-channel evidence must use the stereo layout.";
        return false;
    }
    return true;
}

std::string canonicalJson(const SignalEvidence& evidence, std::string& error) {
    if (!validate(evidence, error)) return {};
    std::ostringstream output;
    output << std::setprecision(17)
           << "{"
           << "\"schema\":\"ventusample.signal-evidence.v1\","
           << "\"version\":1,"
           << "\"source_sha256\":\"" << evidence.sourceSha256 << "\","
           << "\"sample_rate_hz\":" << evidence.sampleRate << ","
           << "\"channels\":" << evidence.channels << ","
           << "\"sample_format\":\"" << sampleFormatName(evidence.sampleFormat) << "\","
           << "\"channel_layout\":\"" << evidence.channelLayout << "\","
           << "\"frame_count\":" << evidence.frameCount << ","
           << "\"analysis_window\":{"
           << "\"start_frame\":" << evidence.windowStart << ","
           << "\"frame_count\":" << evidence.windowFrames << "},"
           << "\"transform_id\":\"" << evidence.transformId << "\","
           << "\"normalization\":\"" << evidence.normalization << "\","
           << "\"measurement_state\":\"" << measurementStateName(evidence.measurementState) << "\","
           << "\"metric_unit\":\"normalized_linear_amplitude\","
           << "\"peak\":" << evidence.peak << ","
           << "\"rms\":" << evidence.rms << ","
           << "\"universal_claim\":false"
           << "}";
    return output.str();
}

} // namespace ventu::evidence
