#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
namespace ventu::synthesis {
enum class WaveformType : std::uint8_t { Sine, Sawtooth, Square, Triangle, WhiteNoise };
struct AudioFormat {
    std::uint32_t sampleRate{48000};
    std::uint16_t channels{2};
    std::size_t maxBlockFrames{256};
    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] std::size_t maxSamplesPerBlock() const noexcept;
};
// A non-owning interleaved block. Construction and processing never allocate.
class AudioBlock final {
public:
    AudioBlock(std::span<float> samples, std::size_t frames, std::uint16_t channels) noexcept;
    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] std::size_t frames() const noexcept;
    [[nodiscard]] std::uint16_t channels() const noexcept;
    [[nodiscard]] std::span<float> samples() noexcept;
    [[nodiscard]] std::span<const float> samples() const noexcept;
    void clear() noexcept;
    bool applyGain(float gain) noexcept;
private:
    std::span<float> samples_;
    std::size_t frames_{0};
    std::uint16_t channels_{0};
    bool valid_{false};
};
class PolyBlepOscillator final {
public:
    explicit PolyBlepOscillator(std::uint32_t seed = 0xA341316Cu) noexcept;
    bool setSampleRate(std::uint32_t sampleRate) noexcept;
    bool setFrequency(float frequencyHz) noexcept;
    void setWaveform(WaveformType waveform) noexcept;
    void reset() noexcept;
    void process(std::span<float> output) noexcept;
    [[nodiscard]] float nextSample() noexcept;
    [[nodiscard]] double phase() const noexcept;
private:
    [[nodiscard]] static double polyBlep(double phase, double phaseStep) noexcept;
    [[nodiscard]] double nextNoise() noexcept;
    double phase_{0.0};
    double phaseStep_{440.0 / 48000.0};
    std::uint32_t sampleRate_{48000};
    float frequencyHz_{440.0F};
    WaveformType waveform_{WaveformType::Sawtooth};
    std::uint32_t initialSeed_{0xA341316Cu};
    std::uint32_t randomState_{0xA341316Cu};
};
enum class AdsrStage : std::uint8_t { Idle, Attack, Decay, Sustain, Release };
struct AdsrParameters {
    float attackSeconds{0.005F};
    float decaySeconds{0.15F};
    float sustainLevel{0.0F};
    float releaseSeconds{0.1F};
};
class AdsrEnvelope final {
public:
    bool configure(std::uint32_t sampleRate, const AdsrParameters& parameters) noexcept;
    void triggerOn() noexcept;
    void triggerOff() noexcept;
    void reset() noexcept;
    [[nodiscard]] float nextSample() noexcept;
    [[nodiscard]] bool isActive() const noexcept;
    [[nodiscard]] AdsrStage stage() const noexcept;
    [[nodiscard]] float value() const noexcept;
private:
    [[nodiscard]] std::size_t durationFrames(float seconds) const noexcept;
    void enterDecay() noexcept;
    void enterIdle() noexcept;
    std::uint32_t sampleRate_{48000};
    AdsrParameters parameters_{};
    AdsrStage stage_{AdsrStage::Idle};
    float value_{0.0F};
    float step_{0.0F};
    std::size_t framesRemaining_{0};
};
struct KickParameters {
    float baseFrequencyHz{48.0F};
    float pitchDropHz{145.0F};
    float drive{1.5F};
    float amplitude{0.95F};
    float clickLevel{0.06F};
};
// Renders one deterministic mono kick into caller-owned memory. The function
// performs no heap allocation and is suitable for offline render workers.
bool renderKick(std::span<float> output, std::uint32_t sampleRate,
                const KickParameters& parameters = {},
                std::uint32_t seed = 0x7E95761Eu) noexcept;
} // namespace ventu::synthesis
