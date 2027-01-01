#include "impact_signal_bus.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace ventu::game_audio {
namespace {

constexpr double kTau = 2.0 * std::numbers::pi_v<double>;
constexpr double kSubFrequencyHz = 32.0;
constexpr double kOutputPeakTarget = 0.79;
constexpr int kTruePeakHalfWindow = 16;
constexpr std::size_t kMaximumFrames = 9'500'000u;

struct ToneProfile {
    double body_hz;
    double transient_gain;
    double body_gain;
    double sub_gain;
    double transient_decay_seconds;
    double body_decay_seconds;
    double sub_decay_seconds;
};

ToneProfile profile_for(ImpactClass impact_class) noexcept {
    switch (impact_class) {
    case ImpactClass::Light:
        return {132.0, 0.19, 0.17, 0.16, 0.010, 0.060, 0.145};
    case ImpactClass::Heavy:
        return {91.0, 0.32, 0.27, 0.43, 0.015, 0.105, 0.235};
    case ImpactClass::Special:
        return {108.0, 0.35, 0.25, 0.47, 0.018, 0.135, 0.275};
    case ImpactClass::Guard:
        return {74.0, 0.12, 0.18, 0.11, 0.007, 0.055, 0.105};
    case ImpactClass::WallSplat:
        return {58.0, 0.31, 0.30, 0.58, 0.020, 0.170, 0.340};
    }
    return {91.0, 0.32, 0.27, 0.43, 0.015, 0.105, 0.235};
}

std::uint32_t hash_noise(std::uint32_t seed, std::uint64_t frame) noexcept {
    std::uint32_t value = seed ^ static_cast<std::uint32_t>(frame)
        ^ static_cast<std::uint32_t>(frame >> 32u);
    value ^= value >> 16u;
    value *= 0x7feb352du;
    value ^= value >> 15u;
    value *= 0x846ca68bu;
    value ^= value >> 16u;
    return value;
}

double noise_at(std::uint32_t seed, std::uint64_t frame) noexcept {
    const auto value = hash_noise(seed, frame);
    return static_cast<double>(value) / 2147483647.5 - 1.0;
}

double sinc(double value) noexcept {
    if (std::abs(value) < 1.0e-12) return 1.0;
    const double angle = std::numbers::pi_v<double> * value;
    return std::sin(angle) / angle;
}

double estimate_true_peak_4x(const std::vector<float>& interleaved, std::size_t frames) noexcept {
    if (frames == 0u) return 0.0;
    double peak = 0.0;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (unsigned phase = 0u; phase < 4u; ++phase) {
            const double position = static_cast<double>(frame)
                + static_cast<double>(phase) * 0.25;
            const auto center = static_cast<long long>(frame);
            double sum = 0.0;
            double weight_sum = 0.0;
            for (int tap = -kTruePeakHalfWindow + 1; tap <= kTruePeakHalfWindow; ++tap) {
                const long long index = center + tap;
                if (index < 0 || static_cast<std::size_t>(index) >= frames) continue;
                const double distance = position - static_cast<double>(index);
                if (std::abs(distance) >= static_cast<double>(kTruePeakHalfWindow)) continue;
                const double window = 0.5 + 0.5 * std::cos(
                    std::numbers::pi_v<double> * distance / static_cast<double>(kTruePeakHalfWindow));
                const double weight = sinc(distance) * window;
                sum += static_cast<double>(interleaved[static_cast<std::size_t>(index) * 2u]) * weight;
                weight_sum += weight;
            }
            if (std::abs(weight_sum) > 1.0e-12)
                peak = std::max(peak, std::abs(sum / weight_sum));
        }
    }
    return peak;
}

bool valid_class(ImpactClass impact_class) noexcept {
    return static_cast<unsigned>(impact_class) <= static_cast<unsigned>(ImpactClass::WallSplat);
}

} // namespace

ImpactRender MaxPuritySignalBus::render(const ImpactRequest& request) {
    ImpactRender result;
    result.sample_rate = request.sample_rate;

    if (request.sample_rate < 8000 || request.sample_rate > 192000) {
        result.error = "sample_rate must be between 8000 and 192000 Hz";
        return result;
    }
    if (request.strength_permille < 100 || request.strength_permille > 1000) {
        result.error = "strength_permille must be between 100 and 1000";
        return result;
    }
    if (request.duration_ms < 80 || request.duration_ms > 1600) {
        result.error = "duration_ms must be between 80 and 1600";
        return result;
    }
    if (!valid_class(request.impact_class)) {
        result.error = "impact_class is outside the versioned class range";
        return result;
    }

    const auto frames64 = static_cast<std::uint64_t>(request.sample_rate)
        * static_cast<std::uint64_t>(request.duration_ms) / 1000u;
    if (frames64 == 0u || frames64 > kMaximumFrames ||
        frames64 > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max() / 2u)) {
        result.error = "requested render exceeds the bounded frame capacity";
        return result;
    }

    const auto frames = static_cast<std::size_t>(frames64);
    const auto profile = profile_for(request.impact_class);
    const double strength = static_cast<double>(request.strength_permille) / 1000.0;

    std::vector<double> mono(frames, 0.0);
    double previous_noise = 0.0;
    double sum = 0.0;
    double sum_squares = 0.0;
    double peak = 0.0;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / request.sample_rate;
        const double white = noise_at(request.seed, static_cast<std::uint64_t>(frame));
        const double high_pass_noise = white - previous_noise * 0.84;
        previous_noise = white;

        const double sub_attack = 1.0 - std::exp(-time / 0.0045);
        const double sub_envelope = sub_attack * std::exp(-time / profile.sub_decay_seconds);
        const double body_attack = 1.0 - std::exp(-time / 0.0018);
        const double body_envelope = body_attack * std::exp(-time / profile.body_decay_seconds);
        const double transient_envelope = std::exp(-time / profile.transient_decay_seconds);

        const double sub = std::sin(kTau * kSubFrequencyHz * time) * profile.sub_gain * sub_envelope;
        const double body = std::sin(kTau * profile.body_hz * time + 0.17)
            * profile.body_gain * body_envelope;
        const double transient = high_pass_noise * profile.transient_gain * transient_envelope;
        const double edge = std::sin(kTau * 1480.0 * time)
            * std::exp(-time / 0.0042) * profile.transient_gain * 0.11;
        const double value = (sub + body + transient + edge) * strength;

        if (!std::isfinite(value)) {
            result.error = "non-finite sample produced during impact synthesis";
            return result;
        }
        mono[frame] = value;
        sum += value;
        sum_squares += value * value;
        peak = std::max(peak, std::abs(value));

    }

    const double dc = sum / static_cast<double>(frames);
    peak = 0.0;
    sum_squares = 0.0;
    for (double& sample : mono) {
        sample -= dc;
        peak = std::max(peak, std::abs(sample));
        sum_squares += sample * sample;
    }

    if (!std::isfinite(peak) || peak <= 1.0e-12) {
        result.error = "impact synthesis produced silence or an invalid peak";
        return result;
    }

    // One constant gain preserves the generated spectrum and envelope shape.
    // No clipping, saturation, random modulation, or per-channel gain mismatch.
    const double output_peak_target = kOutputPeakTarget * strength;
    const double gain = std::min(1.0, output_peak_target / peak);
    result.interleaved.resize(frames * 2u);
    double final_sum = 0.0;
    double final_sum_squares = 0.0;
    double final_peak = 0.0;
    double true_peak = 0.0;
    double final_sub_sine = 0.0;
    double final_sub_cosine = 0.0;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double value = mono[frame] * gain;
        const float output = static_cast<float>(value);
        if (!std::isfinite(output)) {
            result.interleaved.clear();
            result.error = "non-finite output sample rejected by the signal bus";
            return result;
        }
        result.interleaved[frame * 2u] = output;
        result.interleaved[frame * 2u + 1u] = output;
        final_sum += value;
        final_sum_squares += value * value;
        final_peak = std::max(final_peak, std::abs(value));

        const double time = static_cast<double>(frame) / request.sample_rate;
        const double phase = kTau * kSubFrequencyHz * time;
        final_sub_sine += value * std::sin(phase);
        final_sub_cosine += value * std::cos(phase);

    }

    true_peak = estimate_true_peak_4x(result.interleaved, frames);
    true_peak = std::max(true_peak, final_peak);
    const double sub_amplitude = 2.0 * std::hypot(final_sub_sine, final_sub_cosine)
        / static_cast<double>(frames);
    result.metrics.frames = frames;
    result.metrics.sample_peak = final_peak;
    result.metrics.true_peak_estimate = true_peak;
    result.metrics.rms = std::sqrt(final_sum_squares / static_cast<double>(frames));
    result.metrics.dc_offset = final_sum / static_cast<double>(frames);
    result.metrics.sub_32hz_rms = sub_amplitude / std::sqrt(2.0);
    result.metrics.finite = std::isfinite(result.metrics.sample_peak)
        && std::isfinite(result.metrics.true_peak_estimate)
        && std::isfinite(result.metrics.rms)
        && std::isfinite(result.metrics.dc_offset)
        && std::isfinite(result.metrics.sub_32hz_rms);

    if (!result.metrics.finite || result.metrics.sample_peak > 0.9 ||
        result.metrics.true_peak_estimate > 0.94) {
        result.interleaved.clear();
        result.error = "render failed the max-purity headroom gate";
    }
    return result;
}

} // namespace ventu::game_audio
