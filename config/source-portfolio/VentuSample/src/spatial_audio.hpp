#pragma once

#include <cstddef>
#include <span>

namespace ventu {

inline constexpr std::size_t kSpatialAudioMaxVoices = 128u;
inline constexpr std::size_t kSpatialAudioMaxFrames = 4'800'000u;

struct SpatialAudioPosition {
    double x{0.0};
    double y{0.0};
    double z{0.0};
};

struct SpatialAudioListener {
    SpatialAudioPosition position{};
    SpatialAudioPosition right_axis{1.0, 0.0, 0.0};
};

struct SpatialAudioVoice {
    std::span<const float> mono_samples;
    SpatialAudioPosition position{};
    double gain{1.0};
    double reference_distance{1.0};
    double max_distance{100.0};
    double rolloff{1.0};
    bool enabled{true};
};

enum class SpatialAudioStatus {
    Ok,
    InvalidArgument,
    CapacityExceeded
};

struct SpatialAudioMixReport {
    SpatialAudioStatus status{SpatialAudioStatus::InvalidArgument};
    std::size_t frames_processed{0u};
    std::size_t voices_mixed{0u};
    double peak{0.0};
    double rms{0.0};
};

/*
 * Offline, caller-buffered mono-to-stereo spatial mix.
 *
 * Output must contain exactly frames*2 interleaved samples. Sources shorter
 * than frames are zero-padded; sources longer than frames are truncated.
 * Equal-power panning uses the listener right axis. Distance attenuation is
 * bounded inverse-distance rolloff. The final output is saturated to [-1,1].
 *
 * The function allocates no memory, opens no device and schedules no work.
 * All inputs are validated before the output buffer is modified.
 */
SpatialAudioStatus mixSpatialAudio(
    std::span<const SpatialAudioVoice> voices,
    const SpatialAudioListener& listener,
    std::size_t frames,
    std::span<float> interleaved_stereo,
    SpatialAudioMixReport& report
) noexcept;

} // namespace ventu
