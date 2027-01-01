#include "audio_loudness.hpp"
#include "analysis/signal_analysis_v1.h"

#include <cstring>
#include <sstream>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ventu {
namespace {

constexpr std::size_t kMaxFrames = 20u * 1000u * 1000u;
constexpr double kReferenceRate = 48000.0;
constexpr double kAbsoluteGateLufs = -70.0;
constexpr double kRelativeGateOffsetLufs = 10.0;
constexpr double kLoudnessOffset = -0.691;

struct BiquadCoefficients {
    double b0;
    double b1;
    double b2;
    double a1;
    double a2;
};

// ITU-R BS.1770-5 Annex 1, Tables 1 and 2, at 48 kHz.
constexpr BiquadCoefficients kKWeightShelf48k{
    1.53512485958697, -2.69169618940638, 1.19839281085285,
    -1.69065929318241, 0.73248077421585
};
constexpr BiquadCoefficients kKWeightHighPass48k{
    1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621
};

struct Polynomial { double c0; double c1; double c2; };

Polynomial toAnalog(double c0, double c1, double c2, double sampleRate) {
    const double period = 1.0 / sampleRate;
    return {
        c0 + c1 + c2,
        period * (c0 - c2),
        0.25 * period * period * (c0 - c1 + c2)
    };
}

std::array<double, 3> toDigital(const Polynomial& polynomial, double sampleRate) {
    const double twiceRate = 2.0 * sampleRate;
    const double rateSquared = twiceRate * twiceRate;
    return {
        polynomial.c0 + twiceRate * polynomial.c1 + rateSquared * polynomial.c2,
        2.0 * polynomial.c0 - 2.0 * rateSquared * polynomial.c2,
        polynomial.c0 - twiceRate * polynomial.c1 + rateSquared * polynomial.c2
    };
}

BiquadCoefficients coefficientsAtRate(const BiquadCoefficients& reference, int sampleRate) {
    if (sampleRate == static_cast<int>(kReferenceRate)) return reference;

    const auto numerator = toAnalog(reference.b0, reference.b1, reference.b2, kReferenceRate);
    const auto denominator = toAnalog(1.0, reference.a1, reference.a2, kReferenceRate);
    const auto digitalNumerator = toDigital(numerator, static_cast<double>(sampleRate));
    const auto digitalDenominator = toDigital(denominator, static_cast<double>(sampleRate));
    const double a0 = digitalDenominator[0];

    return {
        digitalNumerator[0] / a0,
        digitalNumerator[1] / a0,
        digitalNumerator[2] / a0,
        digitalDenominator[1] / a0,
        digitalDenominator[2] / a0
    };
}

class Biquad {
public:
    explicit Biquad(const BiquadCoefficients& coefficients) : coefficients_(coefficients) {}

    double process(double input) noexcept {
        const double output = coefficients_.b0 * input + state1_;
        state1_ = coefficients_.b1 * input - coefficients_.a1 * output + state2_;
        state2_ = coefficients_.b2 * input - coefficients_.a2 * output;
        return output;
    }

private:
    BiquadCoefficients coefficients_;
    double state1_{0.0};
    double state2_{0.0};
};

class KWeightingFilter {
public:
    explicit KWeightingFilter(int sampleRate)
        : shelf_(coefficientsAtRate(kKWeightShelf48k, sampleRate)),
          highPass_(coefficientsAtRate(kKWeightHighPass48k, sampleRate)) {}

    double process(double sample) noexcept {
        return highPass_.process(shelf_.process(sample));
    }

private:
    Biquad shelf_;
    Biquad highPass_;
};

double blockLoudness(double weightedPower) {
    if (weightedPower <= 0.0) return -std::numeric_limits<double>::infinity();
    return kLoudnessOffset + 10.0 * std::log10(weightedPower);
}

template <typename Visitor>
void visitGatingBlocks(const AudioBuffer& audio, std::size_t blockFrames,
                        std::size_t stepFrames, Visitor&& visitor) {
    const auto channels = static_cast<std::size_t>(audio.channels);
    KWeightingFilter leftFilter(audio.sampleRate);
    KWeightingFilter rightFilter(audio.sampleRate);
    std::vector<double> powerWindow(blockFrames, 0.0);
    double rollingPower = 0.0;

    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        const std::size_t sampleIndex = frame * channels;
        const double left = leftFilter.process(static_cast<double>(audio.samples[sampleIndex]));
        double weightedPower = left * left;

        if (channels == 2u) {
            const double right = rightFilter.process(static_cast<double>(audio.samples[sampleIndex + 1u]));
            weightedPower += right * right;
        }

        const std::size_t slot = frame % blockFrames;
        if (frame >= blockFrames) rollingPower -= powerWindow[slot];
        powerWindow[slot] = weightedPower;
        rollingPower += weightedPower;

        const std::size_t windowEnd = frame + 1u;
        if (windowEnd >= blockFrames && (windowEnd - blockFrames) % stepFrames == 0u) {
            const double meanPower = std::max(0.0, rollingPower / static_cast<double>(blockFrames));
            visitor(meanPower);
        }
    }
}

} // namespace

LoudnessAnalysis analyzeIntegratedLoudness(const AudioBuffer& audio) {
    LoudnessAnalysis report;

    if (audio.sampleRate < 8000 || audio.sampleRate > 192000) {
        report.message = "sample rate must be between 8000 and 192000 Hz";
        return report;
    }
    if (audio.channels != 1 && audio.channels != 2) {
        report.message = "integrated loudness requires mono or stereo channel layout";
        return report;
    }
    if (audio.samples.empty()) {
        report.message = "audio buffer must not be empty";
        return report;
    }

    const auto channels = static_cast<std::size_t>(audio.channels);
    if (audio.samples.size() % channels != 0u) {
        report.message = "audio buffer must contain complete frames";
        return report;
    }

    report.frames = audio.samples.size() / channels;
    if (report.frames > kMaxFrames) {
        report.message = "audio buffer exceeds the 20000000-frame analysis limit";
        return report;
    }
    for (const float sample : audio.samples) {
        if (!std::isfinite(sample)) {
            report.message = "audio buffer contains a non-finite sample";
            return report;
        }
    }

    report.valid = true;
    const auto blockFrames = static_cast<std::size_t>(
        std::llround(static_cast<double>(audio.sampleRate) * 0.4)
    );
    const auto stepFrames = blockFrames / 4u;
    if (report.frames < blockFrames) {
        report.message = "audio is shorter than one 400 ms gating block";
        return report;
    }

    report.blockCount = 1u + (report.frames - blockFrames) / stepFrames;
    double absolutePowerSum = 0.0;

    visitGatingBlocks(audio, blockFrames, stepFrames, [&](double power) {
        if (blockLoudness(power) > kAbsoluteGateLufs) {
            absolutePowerSum += power;
            ++report.absoluteGatedBlockCount;
        }
    });

    if (report.absoluteGatedBlockCount == 0u) {
        report.message = "no gating blocks exceed the -70 LUFS absolute gate";
        return report;
    }

    const double absoluteMeanPower = absolutePowerSum /
        static_cast<double>(report.absoluteGatedBlockCount);
    const double absoluteGatedLufs = blockLoudness(absoluteMeanPower);
    report.relativeGateLufs = absoluteGatedLufs - kRelativeGateOffsetLufs;

    double relativePowerSum = 0.0;
    visitGatingBlocks(audio, blockFrames, stepFrames, [&](double power) {
        const double loudness = blockLoudness(power);
        if (loudness > kAbsoluteGateLufs && loudness > *report.relativeGateLufs) {
            relativePowerSum += power;
            ++report.relativeGatedBlockCount;
        }
    });

    if (report.relativeGatedBlockCount == 0u) {
        report.message = "no gating blocks remain after relative gating";
        return report;
    }

    const double integratedMeanPower = relativePowerSum /
        static_cast<double>(report.relativeGatedBlockCount);
    report.integratedLufs = blockLoudness(integratedMeanPower);
    report.message = "ok";
    return report;
}

} // namespace ventu


extern "C" int32_t ventusample_audio_loudness_analyze_v1(
    const ventusample_audio_buffer_view_v1 *audio,
    ventusample_audio_loudness_v1 *report) {
    if (audio == nullptr || report == nullptr || audio->samples == nullptr ||
        audio->frames == 0u || audio->frames > UINT64_C(20000000) ||
        audio->sample_rate != VENTUSAMPLE_AUDIO_LOUDNESS_SAMPLE_RATE ||
        (audio->channels != 1u && audio->channels != 2u) ||
        audio->frames > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max()) /
                            audio->channels) {
        return VENTUSAMPLE_AUDIO_LOUDNESS_INVALID_ARGUMENT;
    }
    if (report->struct_size < VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE)
        return VENTUSAMPLE_AUDIO_LOUDNESS_BUFFER_TOO_SMALL;
    if (report->struct_size != VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE ||
        report->abi_version != VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION) {
        return VENTUSAMPLE_AUDIO_LOUDNESS_INVALID_ARGUMENT;
    }

    ventu::AudioBuffer buffer;
    buffer.sampleRate = static_cast<int>(audio->sample_rate);
    buffer.channels = static_cast<int>(audio->channels);
    const auto sampleCount = static_cast<std::size_t>(audio->frames) *
                             static_cast<std::size_t>(audio->channels);
    buffer.samples.assign(audio->samples, audio->samples + sampleCount);

    const auto analysis = ventu::analyzeIntegratedLoudness(buffer);
    if (!analysis.valid) return VENTUSAMPLE_AUDIO_LOUDNESS_INVALID_ARGUMENT;

    ventusample_audio_loudness_v1 result{};
    result.struct_size = VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE;
    result.abi_version = VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION;
    result.sample_rate = audio->sample_rate;
    result.channels = audio->channels;
    result.frames = audio->frames;
    result.integrated_blocks_total =
        static_cast<uint32_t>(analysis.blockCount);
    result.integrated_blocks_used =
        static_cast<uint32_t>(analysis.relativeGatedBlockCount);
    if (analysis.integratedLufs.has_value() &&
        std::isfinite(*analysis.integratedLufs)) {
        result.integrated_lufs = *analysis.integratedLufs;
        result.integrated_valid = 1u;
    }

    // v1 of this implementation intentionally exposes integrated loudness only.
    // Momentary and short-term fields remain zero/invalid until separately implemented.
    *report = result;
    return VENTUSAMPLE_AUDIO_LOUDNESS_OK;
}

extern "C" int32_t ventusample_audio_loudness_json_v1(
    const ventusample_audio_loudness_v1 *report,
    char *output,
    uint64_t capacity,
    uint64_t *written) {
    if (report == nullptr || output == nullptr || written == nullptr ||
        report->struct_size != VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE ||
        report->abi_version != VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION ||
        report->sample_rate != VENTUSAMPLE_AUDIO_LOUDNESS_SAMPLE_RATE ||
        (report->channels != 1u && report->channels != 2u) ||
        report->frames == 0u || report->integrated_valid > 1u ||
        report->momentary_valid > 1u || report->short_term_valid > 1u ||
        report->integrated_blocks_used > report->integrated_blocks_total ||
        (report->integrated_valid != 0u &&
         !std::isfinite(report->integrated_lufs))) {
        return VENTUSAMPLE_AUDIO_LOUDNESS_INVALID_ARGUMENT;
    }

    std::ostringstream json;
    json << "{\"schema\":\"ventusample.audio-loudness.v1\""
         << ",\"sample_rate\":" << report->sample_rate
         << ",\"channels\":" << report->channels
         << ",\"frames\":" << report->frames
         << ",\"integrated_lufs_milli\":";
    if (report->integrated_valid != 0u) {
        json << static_cast<long long>(std::llround(report->integrated_lufs * 1000.0));
    } else {
        json << "null";
    }
    json << ",\"integrated_blocks_total\":" << report->integrated_blocks_total
         << ",\"integrated_blocks_used\":" << report->integrated_blocks_used
         << ",\"momentary_valid\":false,\"short_term_valid\":false}";

    const std::string payload = json.str();
    if (capacity <= static_cast<uint64_t>(payload.size()))
        return VENTUSAMPLE_AUDIO_LOUDNESS_BUFFER_TOO_SMALL;

    std::memcpy(output, payload.c_str(), payload.size() + 1u);
    *written = static_cast<uint64_t>(payload.size());
    return VENTUSAMPLE_AUDIO_LOUDNESS_OK;
}
