#include "spatial_audio.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ventu {
namespace {

constexpr double kMaximumPosition = 1'000'000.0;
constexpr double kMaximumGain = 8.0;
constexpr double kMaximumSourceSample = 16.0;
constexpr double kMinimumReferenceDistance = 0.01;
constexpr double kMaximumDistance = 1'000'000.0;
constexpr double kMaximumRolloff = 16.0;

bool valid_position(const SpatialAudioPosition& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z) &&
           std::abs(value.x) <= kMaximumPosition &&
           std::abs(value.y) <= kMaximumPosition &&
           std::abs(value.z) <= kMaximumPosition;
}

double length(const SpatialAudioPosition& value) noexcept {
    return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
}

bool validate_voice(const SpatialAudioVoice& voice) noexcept {
    if (!valid_position(voice.position) ||
        !std::isfinite(voice.gain) || voice.gain < 0.0 ||
        voice.gain > kMaximumGain ||
        !std::isfinite(voice.reference_distance) ||
        voice.reference_distance < kMinimumReferenceDistance ||
        voice.reference_distance > kMaximumDistance ||
        !std::isfinite(voice.max_distance) ||
        voice.max_distance < voice.reference_distance ||
        voice.max_distance > kMaximumDistance ||
        !std::isfinite(voice.rolloff) || voice.rolloff < 0.0 ||
        voice.rolloff > kMaximumRolloff ||
        voice.mono_samples.size() > kSpatialAudioMaxFrames) {
        return false;
    }

    for (const float sample : voice.mono_samples) {
        const double value = static_cast<double>(sample);
        if (!std::isfinite(value) || std::abs(value) > kMaximumSourceSample) {
            return false;
        }
    }
    return true;
}

bool validate_listener(const SpatialAudioListener& listener) noexcept {
    if (!valid_position(listener.position) || !valid_position(listener.right_axis)) {
        return false;
    }
    const double axis_length = length(listener.right_axis);
    return std::isfinite(axis_length) && axis_length > 1.0e-9;
}

struct VoiceGains {
    double left{0.0};
    double right{0.0};
    bool audible{false};
};

VoiceGains calculate_gains(const SpatialAudioVoice& voice,
                           const SpatialAudioListener& listener,
                           const SpatialAudioPosition& normalized_right) noexcept {
    const SpatialAudioPosition delta{
        voice.position.x - listener.position.x,
        voice.position.y - listener.position.y,
        voice.position.z - listener.position.z
    };
    const double distance = length(delta);
    if (distance > voice.max_distance || voice.gain == 0.0) {
        return {};
    }

    double pan = 0.0;
    if (distance > 1.0e-9) {
        pan = (delta.x * normalized_right.x +
               delta.y * normalized_right.y +
               delta.z * normalized_right.z) / distance;
    }
    pan = std::clamp(pan, -1.0, 1.0);

    const double excess_distance = std::max(0.0, distance - voice.reference_distance);
    const double attenuation = voice.reference_distance /
        (voice.reference_distance + voice.rolloff * excess_distance);
    const double amplitude = voice.gain * attenuation;
    const double left_pan = std::sqrt((1.0 - pan) * 0.5);
    const double right_pan = std::sqrt((1.0 + pan) * 0.5);
    return VoiceGains{amplitude * left_pan, amplitude * right_pan, true};
}

} // namespace

SpatialAudioStatus mixSpatialAudio(
    std::span<const SpatialAudioVoice> voices,
    const SpatialAudioListener& listener,
    std::size_t frames,
    std::span<float> interleaved_stereo,
    SpatialAudioMixReport& report
) noexcept {
    report = {};
    report.status = SpatialAudioStatus::InvalidArgument;

    if (voices.size() > kSpatialAudioMaxVoices ||
        frames == 0u || frames > kSpatialAudioMaxFrames) {
        report.status = SpatialAudioStatus::CapacityExceeded;
        return report.status;
    }
    if (interleaved_stereo.size() != frames * 2u ||
        !validate_listener(listener)) {
        return report.status;
    }
    for (const auto& voice : voices) {
        if (!validate_voice(voice)) {
            return report.status;
        }
    }

    const double right_length = length(listener.right_axis);
    const SpatialAudioPosition normalized_right{
        listener.right_axis.x / right_length,
        listener.right_axis.y / right_length,
        listener.right_axis.z / right_length
    };

    /* All possible error conditions have been checked before this point. */
    std::fill(interleaved_stereo.begin(), interleaved_stereo.end(), 0.0f);
    std::size_t voices_mixed = 0u;
    for (const auto& voice : voices) {
        if (!voice.enabled) {
            continue;
        }
        const VoiceGains gains = calculate_gains(voice, listener, normalized_right);
        if (!gains.audible) {
            continue;
        }
        ++voices_mixed;
        const std::size_t source_frames = std::min(frames, voice.mono_samples.size());
        for (std::size_t frame = 0u; frame < source_frames; ++frame) {
            const double sample = static_cast<double>(voice.mono_samples[frame]);
            const std::size_t output_index = frame * 2u;
            const double left = static_cast<double>(interleaved_stereo[output_index]) +
                                sample * gains.left;
            const double right = static_cast<double>(interleaved_stereo[output_index + 1u]) +
                                 sample * gains.right;
            interleaved_stereo[output_index] =
                static_cast<float>(std::clamp(left, -1.0, 1.0));
            interleaved_stereo[output_index + 1u] =
                static_cast<float>(std::clamp(right, -1.0, 1.0));
        }
    }

    double square_sum = 0.0;
    double peak = 0.0;
    for (const float sample : interleaved_stereo) {
        const double value = static_cast<double>(sample);
        peak = std::max(peak, std::abs(value));
        square_sum += value * value;
    }

    report.status = SpatialAudioStatus::Ok;
    report.frames_processed = frames;
    report.voices_mixed = voices_mixed;
    report.peak = peak;
    report.rms = std::sqrt(square_sum /
        static_cast<double>(interleaved_stereo.size()));
    return report.status;
}

} // namespace ventu
