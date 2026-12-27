#include "procedural_synthesis.hpp"
#include <algorithm>
#include <cmath>
namespace ventu::synthesis {
namespace {
constexpr std::uint32_t kMinimumSampleRate = 8000;
constexpr std::uint32_t kMaximumSampleRate = 384000;
constexpr std::size_t kMaximumBlockFrames = 65536;
constexpr std::size_t kMaximumRenderSeconds = 10;
constexpr double kTwoPi = 6.28318530717958647692;
[[nodiscard]] bool isFinite(float value) noexcept {
    return std::isfinite(static_cast<double>(value));
}
[[nodiscard]] std::uint32_t normalizeSeed(std::uint32_t seed) noexcept {
    return seed == 0U ? 0xA341316Cu : seed;
}
} // namespace
bool AudioFormat::isValid() const noexcept {
    return sampleRate >= kMinimumSampleRate && sampleRate <= kMaximumSampleRate &&
           channels >= 1U && channels <= 32U &&
           maxBlockFrames >= 1U && maxBlockFrames <= kMaximumBlockFrames;
}
std::size_t AudioFormat::maxSamplesPerBlock() const noexcept {
    if (!isValid()) return 0U;
    return maxBlockFrames * static_cast<std::size_t>(channels);
}
AudioBlock::AudioBlock(std::span<float> samples, std::size_t frames,
                       std::uint16_t channels) noexcept
    : frames_(frames), channels_(channels) {
    if (channels == 0U || channels > 32U ||
        frames > samples.size() / static_cast<std::size_t>(channels)) return;
    const std::size_t requiredSamples = frames * static_cast<std::size_t>(channels);
    samples_ = samples.first(requiredSamples);
    valid_ = true;
}
bool AudioBlock::isValid() const noexcept { return valid_; }
std::size_t AudioBlock::frames() const noexcept { return valid_ ? frames_ : 0U; }
std::uint16_t AudioBlock::channels() const noexcept { return valid_ ? channels_ : 0U; }
std::span<float> AudioBlock::samples() noexcept { return samples_; }
std::span<const float> AudioBlock::samples() const noexcept { return samples_; }
void AudioBlock::clear() noexcept {
    if (valid_) std::fill(samples_.begin(), samples_.end(), 0.0F);
}
bool AudioBlock::applyGain(float gain) noexcept {
    if (!valid_ || !isFinite(gain) || std::abs(gain) > 64.0F) return false;
    // Validate before writing so a malformed block is never half-processed.
    for (const float sample : samples_) {
        const float scaled = sample * gain;
        if (!isFinite(sample) || !isFinite(scaled)) return false;
    }
    for (float& sample : samples_) sample *= gain;
    return true;
}
PolyBlepOscillator::PolyBlepOscillator(std::uint32_t seed) noexcept
    : initialSeed_(normalizeSeed(seed)), randomState_(initialSeed_) {}
bool PolyBlepOscillator::setSampleRate(std::uint32_t sampleRate) noexcept {
    if (sampleRate < kMinimumSampleRate || sampleRate > kMaximumSampleRate ||
        static_cast<double>(frequencyHz_) >= static_cast<double>(sampleRate) * 0.45) return false;
    sampleRate_ = sampleRate;
    phaseStep_ = static_cast<double>(frequencyHz_) / static_cast<double>(sampleRate_);
    return true;
}
bool PolyBlepOscillator::setFrequency(float frequencyHz) noexcept {
    if (!isFinite(frequencyHz) || frequencyHz <= 0.0F ||
        static_cast<double>(frequencyHz) >= static_cast<double>(sampleRate_) * 0.45) return false;
    frequencyHz_ = frequencyHz;
    phaseStep_ = static_cast<double>(frequencyHz_) / static_cast<double>(sampleRate_);
    return true;
}
void PolyBlepOscillator::setWaveform(WaveformType waveform) noexcept { waveform_ = waveform; }
void PolyBlepOscillator::reset() noexcept {
    phase_ = 0.0;
    randomState_ = initialSeed_;
}
void PolyBlepOscillator::process(std::span<float> output) noexcept {
    for (float& sample : output) sample = nextSample();
}
double PolyBlepOscillator::polyBlep(double phase, double phaseStep) noexcept {
    if (phase < phaseStep) {
        const double normalized = phase / phaseStep;
        return normalized + normalized - normalized * normalized - 1.0;
    }
    if (phase > 1.0 - phaseStep) {
        const double normalized = (phase - 1.0) / phaseStep;
        return normalized * normalized + normalized + normalized + 1.0;
    }
    return 0.0;
}
double PolyBlepOscillator::nextNoise() noexcept {
    std::uint32_t value = randomState_;
    value ^= value << 13U;
    value ^= value >> 17U;
    value ^= value << 5U;
    randomState_ = value;
    return static_cast<double>(value) * (2.0 / 4294967295.0) - 1.0;
}
float PolyBlepOscillator::nextSample() noexcept {
    double sample = 0.0;
    switch (waveform_) {
    case WaveformType::Sine:
        sample = std::sin(kTwoPi * phase_);
        break;
    case WaveformType::Sawtooth:
        sample = (2.0 * phase_ - 1.0) - polyBlep(phase_, phaseStep_);
        break;
    case WaveformType::Square: {
        const double shiftedPhase = phase_ < 0.5 ? phase_ + 0.5 : phase_ - 0.5;
        sample = (phase_ < 0.5 ? 1.0 : -1.0) +
                 polyBlep(phase_, phaseStep_) - polyBlep(shiftedPhase, phaseStep_);
        break;
    }
    case WaveformType::Triangle:
        // Continuous waveform: no value discontinuities at the corners.
        sample = 1.0 - 4.0 * std::abs(phase_ - 0.5);
        break;
    case WaveformType::WhiteNoise:
        sample = nextNoise();
        break;
    }
    phase_ += phaseStep_;
    if (phase_ >= 1.0) phase_ -= 1.0;
    return static_cast<float>(sample);
}
double PolyBlepOscillator::phase() const noexcept { return phase_; }
bool AdsrEnvelope::configure(std::uint32_t sampleRate,
                             const AdsrParameters& parameters) noexcept {
    if (sampleRate < kMinimumSampleRate || sampleRate > kMaximumSampleRate ||
        !isFinite(parameters.attackSeconds) || !isFinite(parameters.decaySeconds) ||
        !isFinite(parameters.sustainLevel) || !isFinite(parameters.releaseSeconds) ||
        parameters.attackSeconds < 0.0F || parameters.attackSeconds > 30.0F ||
        parameters.decaySeconds < 0.0F || parameters.decaySeconds > 30.0F ||
        parameters.sustainLevel < 0.0F || parameters.sustainLevel > 1.0F ||
        parameters.releaseSeconds < 0.0F || parameters.releaseSeconds > 30.0F) return false;
    sampleRate_ = sampleRate;
    parameters_ = parameters;
    reset();
    return true;
}
std::size_t AdsrEnvelope::durationFrames(float seconds) const noexcept {
    const double frameCount = std::round(static_cast<double>(seconds) * sampleRate_);
    if (frameCount <= 0.0) return 0U;
    return static_cast<std::size_t>(frameCount);
}
void AdsrEnvelope::triggerOn() noexcept {
    value_ = 0.0F;
    stage_ = AdsrStage::Attack;
    framesRemaining_ = durationFrames(parameters_.attackSeconds);
    step_ = framesRemaining_ == 0U ? 0.0F : 1.0F / static_cast<float>(framesRemaining_);
    if (framesRemaining_ == 0U) {
        value_ = 1.0F;
        enterDecay();
    }
}
void AdsrEnvelope::triggerOff() noexcept {
    if (stage_ == AdsrStage::Idle) return;
    framesRemaining_ = durationFrames(parameters_.releaseSeconds);
    if (framesRemaining_ == 0U || value_ <= 0.0F) {
        enterIdle();
        return;
    }
    step_ = value_ / static_cast<float>(framesRemaining_);
    stage_ = AdsrStage::Release;
}
void AdsrEnvelope::reset() noexcept {
    stage_ = AdsrStage::Idle;
    value_ = 0.0F;
    step_ = 0.0F;
    framesRemaining_ = 0U;
}
void AdsrEnvelope::enterDecay() noexcept {
    framesRemaining_ = durationFrames(parameters_.decaySeconds);
    if (framesRemaining_ == 0U) {
        value_ = parameters_.sustainLevel;
        stage_ = value_ > 0.0F ? AdsrStage::Sustain : AdsrStage::Idle;
        step_ = 0.0F;
        return;
    }
    step_ = (1.0F - parameters_.sustainLevel) / static_cast<float>(framesRemaining_);
    stage_ = AdsrStage::Decay;
}
void AdsrEnvelope::enterIdle() noexcept {
    stage_ = AdsrStage::Idle;
    value_ = 0.0F;
    step_ = 0.0F;
    framesRemaining_ = 0U;
}
float AdsrEnvelope::nextSample() noexcept {
    switch (stage_) {
    case AdsrStage::Idle:
        return 0.0F;
    case AdsrStage::Attack:
        value_ += step_;
        if (framesRemaining_ > 0U) --framesRemaining_;
        if (framesRemaining_ == 0U) {
            value_ = 1.0F;
            enterDecay();
        }
        break;
    case AdsrStage::Decay:
        value_ -= step_;
        if (framesRemaining_ > 0U) --framesRemaining_;
        if (framesRemaining_ == 0U) {
            value_ = parameters_.sustainLevel;
            stage_ = value_ > 0.0F ? AdsrStage::Sustain : AdsrStage::Idle;
            step_ = 0.0F;
        }
        break;
    case AdsrStage::Sustain:
        value_ = parameters_.sustainLevel;
        break;
    case AdsrStage::Release:
        value_ -= step_;
        if (framesRemaining_ > 0U) --framesRemaining_;
        if (framesRemaining_ == 0U || value_ <= 0.0F) enterIdle();
        break;
    }
    return value_;
}
bool AdsrEnvelope::isActive() const noexcept { return stage_ != AdsrStage::Idle; }
AdsrStage AdsrEnvelope::stage() const noexcept { return stage_; }
float AdsrEnvelope::value() const noexcept { return value_; }
bool renderKick(std::span<float> output, std::uint32_t sampleRate,
                const KickParameters& parameters, std::uint32_t seed) noexcept {
    if (output.empty() || sampleRate < kMinimumSampleRate || sampleRate > kMaximumSampleRate ||
        output.size() > static_cast<std::size_t>(sampleRate) * kMaximumRenderSeconds ||
        !isFinite(parameters.baseFrequencyHz) || !isFinite(parameters.pitchDropHz) ||
        !isFinite(parameters.drive) || !isFinite(parameters.amplitude) ||
        !isFinite(parameters.clickLevel) ||
        parameters.baseFrequencyHz < 10.0F || parameters.pitchDropHz < 0.0F ||
        parameters.drive < 0.0F || parameters.drive > 10.0F ||
        parameters.amplitude < 0.0F || parameters.amplitude > 2.0F ||
        parameters.clickLevel < 0.0F || parameters.clickLevel > 0.5F ||
        static_cast<double>(parameters.baseFrequencyHz + parameters.pitchDropHz) >=
            static_cast<double>(sampleRate) * 0.45) return false;
    const float durationSeconds = static_cast<float>(output.size()) /
                                  static_cast<float>(sampleRate);
    AdsrEnvelope amplitudeEnvelope;
    AdsrEnvelope pitchEnvelope;
    const AdsrParameters amplitudeParameters{0.001F, durationSeconds * 0.85F, 0.0F, 0.0F};
    const AdsrParameters pitchParameters{0.001F, 0.08F, 0.0F, 0.0F};
    if (!amplitudeEnvelope.configure(sampleRate, amplitudeParameters) ||
        !pitchEnvelope.configure(sampleRate, pitchParameters)) return false;
    PolyBlepOscillator oscillator(seed);
    PolyBlepOscillator clickNoise(seed ^ 0x9E3779B9u);
    oscillator.setWaveform(WaveformType::Sine);
    clickNoise.setWaveform(WaveformType::WhiteNoise);
    if (!oscillator.setSampleRate(sampleRate) || !clickNoise.setSampleRate(sampleRate)) return false;
    amplitudeEnvelope.triggerOn();
    pitchEnvelope.triggerOn();
    for (std::size_t frame = 0; frame < output.size(); ++frame) {
        float& sample = output[frame];
        const float pitch = pitchEnvelope.nextSample();
        const float amplitude = amplitudeEnvelope.nextSample() * parameters.amplitude;
        const float frequency = parameters.baseFrequencyHz + parameters.pitchDropHz * pitch;
        if (!oscillator.setFrequency(frequency)) return false;
        const double elapsedSeconds = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const float click = clickNoise.nextSample() * parameters.clickLevel *
                            static_cast<float>(std::exp(-elapsedSeconds * 520.0));
        const float raw = oscillator.nextSample() * amplitude + click;
        sample = std::tanh(raw * parameters.drive);
    }
    return true;
}
} // namespace ventu::synthesis
