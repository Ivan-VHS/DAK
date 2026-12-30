#pragma once

#include "daw_engine.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace ventu::utka {

enum class Effect : std::uint8_t { MixCore, GlueMax, ToneFlex, SpaceX, MasterPro };

struct ParameterInfo final {
    std::string_view name;
    std::string_view unit;
    double minimum;
    double maximum;
    double initial;
};

struct EffectInfo final {
    Effect effect;
    std::string_view id;
    std::string_view name;
    std::string_view description;
    std::size_t parameterCount;
};

[[nodiscard]] const std::array<EffectInfo, 5>& effects() noexcept;
[[nodiscard]] const std::array<std::string_view, 24>& genres() noexcept;
[[nodiscard]] const std::vector<ParameterInfo>& parameters(Effect effect);

class Processor final : public daw::AudioProcessor {
public:
    explicit Processor(Effect effect, std::size_t genreIndex = 0u);
    ~Processor() override = default;
    Processor(const Processor&) = delete;
    Processor& operator=(const Processor&) = delete;

    [[nodiscard]] Effect effect() const noexcept { return effect_; }
    [[nodiscard]] std::string_view name() const noexcept;
    [[nodiscard]] std::size_t genreIndex() const noexcept { return genreIndex_.load(std::memory_order_relaxed); }
    [[nodiscard]] bool setGenre(std::size_t genreIndex) noexcept;
    [[nodiscard]] bool setParameter(std::size_t index, double value) noexcept;
    [[nodiscard]] double parameter(std::size_t index) const noexcept;

    [[nodiscard]] bool prepare(unsigned sampleRate, std::size_t maxBlockFrames,
                               std::string& error) override;
    [[nodiscard]] bool process(float* left, float* right, std::size_t frames) noexcept override;
    void reset() noexcept override;
    [[nodiscard]] std::size_t latencyFrames() const noexcept override { return 0u; }
    [[nodiscard]] std::size_t tailFrames() const noexcept override;

private:
    struct Biquad {
        double b0{1.0}, b1{}, b2{}, a1{}, a2{}, z1{}, z2{};
        void identity() noexcept;
        void reset() noexcept;
        void lowPass(double sampleRate, double frequency, double q = 0.7071067811865476) noexcept;
        void highPass(double sampleRate, double frequency, double q = 0.7071067811865476) noexcept;
        void peak(double sampleRate, double frequency, double q, double gainDb) noexcept;
        void lowShelf(double sampleRate, double frequency, double gainDb) noexcept;
        void highShelf(double sampleRate, double frequency, double gainDb) noexcept;
        [[nodiscard]] double run(double input) noexcept;
    };
    struct Compressor {
        double envelope{}, gain{1.0}, attack{0.99}, release{0.999}, threshold{-18.0}, ratio{2.0}, knee{6.0};
        void configure(double sr, double thresholdDb, double ratioValue, double attackMs,
                       double releaseMs, double kneeDb) noexcept;
        void reset() noexcept;
        void run(double& left, double& right, double keyPeak = -1.0) noexcept;
    };

    void configureFromParameters() noexcept;
    void processSample(double& left, double& right) noexcept;
    [[nodiscard]] double read(std::size_t index) const noexcept;
    void setDefaults() noexcept;

    Effect effect_;
    std::array<std::atomic<double>, 14> values_{};
    std::atomic<std::size_t> genreIndex_{0u};
    std::atomic<std::uint32_t> revision_{1u};
    std::uint32_t configuredRevision_{0u};
    unsigned sampleRate_{48000u};
    std::size_t maxBlockFrames_{0u};
    bool prepared_{false};

    Biquad hpL_, hpR_, lowL_, lowR_, midL_, midR_, highL_, highR_;
    Biquad detectorL_, detectorR_, widthLowL_, widthLowR_;
    Compressor comp_, lowComp_, midComp_, highComp_;
    double gateEnvelope_{0.0}, gateGain_{1.0}, deEssEnvelope_{0.0}, deEssGain_{1.0};
    double gateAttack_{0.0}, gateRelease_{0.0}, deEssAttack_{0.0}, deEssRelease_{0.0};
    double drive_{1.0}, tape_{0.0}, exciter_{0.0}, wet_{1.0}, outputGain_{1.0};
    double width_{1.0}, reverbMix_{0.0}, decay_{1.2}, feedback_{0.22}, delayMix_{0.0};
    double delaySamples_{1.0}, preDelaySamples_{0.0}, monoBass_{120.0}, lowCoefficient_{0.0};
    double limiterCeiling_{0.891250938}, limiterRelease_{0.999}, limiterGain_{1.0}, limiterDrive_{1.0};
    double deEssAmount_{0.0};
    std::array<std::vector<double>, 4> combL_, combR_;
    std::array<std::size_t, 4> combPosL_{}, combPosR_{};
    std::array<double, 4> combFeedback_{};
    std::vector<double> delayL_, delayR_, preDelayL_, preDelayR_;
    std::size_t delayPos_{0u}, preDelayPos_{0u};
    double lowStateL_{0.0}, lowStateR_{0.0};
};

[[nodiscard]] std::shared_ptr<Processor> makeProcessor(Effect effect,
                                                        std::size_t genreIndex = 0u);

} // namespace ventu::utka
