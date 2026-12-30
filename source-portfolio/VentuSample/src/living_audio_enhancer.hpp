#pragma once

#include "generator.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu {

struct LivingAudioOptions {
    bool enabled{false};
    float warmth{0.35F};
    float transientPunch{0.25F};
    float stereoWidth{0.45F};
    float deHarsh{0.30F};
    float noiseAmount{0.00004F};
    float outputCeiling{0.98F};
    std::uint32_t seed{0x9E3779B9u};
};

struct LivingAudioReport {
    bool valid{false};
    bool processed{false};
    std::string message;
    std::size_t frames{0};
    std::size_t latencyFrames{0};
    double inputSamplePeak{0.0};
    double outputSamplePeak{0.0};
    double inputRms{0.0};
    double outputRms{0.0};
};

// Prepared streaming processor. prepare() owns all memory allocation;
// processBlock() performs bounded work without allocating or taking locks.
// The caller must keep one instance per independent audio stream.
class LivingAudioEnhancer {
public:
    bool prepare(int sampleRate, int channels, double lookaheadMs = 2.0,
                 double releaseMs = 80.0, unsigned oversampling = 4u) noexcept;
    void reset(std::uint32_t seed = 0x9E3779B9u) noexcept;

    // Input and output are interleaved float frames. Exact in-place processing
    // is supported. Partial overlap is not supported.
    bool processBlock(const float* input, float* output, std::size_t frames,
                      const LivingAudioOptions& options) noexcept;

    std::size_t latencyFrames() const noexcept;
    int channels() const noexcept { return _channels; }
    int sampleRate() const noexcept { return _sampleRate; }
    bool prepared() const noexcept { return _prepared; }

private:
    static constexpr std::size_t kMaxChannels = 2u;
    static constexpr std::size_t kMaxBlockFrames = 1u << 20u;

    float nextNoise() noexcept;
    double filterHighRateSample(std::size_t channel, double input) noexcept;
    bool validOptions(const LivingAudioOptions& options) const noexcept;

    int _sampleRate{0};
    int _channels{0};
    unsigned _oversampling{0u};
    std::size_t _lookaheadFrames{0u};
    std::size_t _latencyFrames{0u};
    std::size_t _firTaps{0u};
    std::size_t _firCursor{0u};
    std::size_t _delayCapacity{0u};
    std::size_t _peakCapacity{0u};
    std::size_t _peakHead{0u};
    std::size_t _peakTail{0u};
    std::size_t _peakCount{0u};
    std::uint64_t _frameCounter{0u};
    bool _prepared{false};

    std::vector<double> _firCoefficients;
    std::vector<double> _firHistory;
    std::vector<float> _delayRing;
    std::vector<double> _peakValues;
    std::vector<std::uint64_t> _peakIndices;

    std::array<double, kMaxChannels> _previousInput{};
    std::array<double, kMaxChannels> _dcPreviousInput{};
    std::array<double, kMaxChannels> _dcPreviousOutput{};
    std::array<double, kMaxChannels> _drift{};
    std::array<double, kMaxChannels> _harshZ1{};
    std::array<double, kMaxChannels> _harshZ2{};
    std::array<double, kMaxChannels> _harshEnvelope{};

    double _dcCoefficient{0.0};
    double _sideLowPassCoefficient{0.0};
    double _fastAttack{0.0};
    double _fastRelease{0.0};
    double _slowAttack{0.0};
    double _slowRelease{0.0};
    double _harshAttack{0.0};
    double _harshRelease{0.0};
    double _limiterRelease{0.0};
    double _parameterSmoothing{0.0};

    double _bandB0{0.0};
    double _bandB1{0.0};
    double _bandB2{0.0};
    double _bandA1{0.0};
    double _bandA2{0.0};

    double _fastEnvelope{0.0};
    double _slowEnvelope{0.0};
    double _sideLow{0.0};
    double _limiterGain{1.0};
    double _currentWarmth{0.0};
    double _currentPunch{0.0};
    double _currentWidth{0.0};
    double _currentDeHarsh{0.0};
    double _currentNoise{0.0};
    std::uint32_t _rngState{0x9E3779B9u};
};

// Transactional offline adapter used by the deterministic pack renderer.
// It preserves frame count and commits to audio.samples only on success.
LivingAudioReport enhanceAudio(AudioBuffer& audio,
                               const LivingAudioOptions& options,
                               double lookaheadMs = 2.0,
                               double releaseMs = 80.0,
                               unsigned oversampling = 4u);

} // namespace ventu
