#include "utka_master_suite.hpp"
#include "utka_genre_presets.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ventu::utka {
namespace {
constexpr double kPi = std::numbers::pi_v<double>;
constexpr double kEpsilon = 1.0e-12;
constexpr std::size_t kMaxParameters = 14u;

double coefficient(double sr, double ms) noexcept {
    return std::exp(-1.0 / (std::max(8000.0, sr) * std::max(.0001, ms * .001)));
}
double dbToGain(double db) noexcept { return std::pow(10.0, db / 20.0); }
double clampFrequency(double hz, double sr) noexcept {
    return std::clamp(hz, 10.0, std::max(11.0, sr * .45));
}

const std::array<EffectInfo, 5> kEffects{{
    {Effect::MixCore, "mix-core", "MixCore", "Channel tone, compression, gate and de-essing.", 14u},
    {Effect::GlueMax, "glue-max", "GlueMax", "Linked three-band bus compression and parallel blend.", 12u},
    {Effect::ToneFlex, "tone-flex", "ToneFlex", "Three-band tone, drive, tape colour and excitation.", 12u},
    {Effect::SpaceX, "space-x", "SpaceX", "Stereo width, room reflections, pre-delay and ping-pong echo.", 8u},
    {Effect::MasterPro, "master-pro", "MasterPro", "Master tone, mono bass, stereo width and sample-peak safety.", 10u}
}};

const std::array<std::vector<ParameterInfo>, 5> kParameterSets{{
    std::vector<ParameterInfo>{
        {"High Pass", "Hz", 20, 500, 30}, {"Low Frequency", "Hz", 40, 350, 120},
        {"Low Gain", "dB", -12, 12, 0}, {"Mid Frequency", "Hz", 100, 12000, 420},
        {"Mid Gain", "dB", -12, 12, 0}, {"Mid Q", "", .35, 5, 1.1},
        {"High Frequency", "Hz", 2500, 18000, 11000}, {"High Gain", "dB", -12, 12, 0},
        {"Comp Threshold", "dB", -48, 0, -18}, {"Comp Ratio", ":1", 1, 12, 2.5},
        {"Attack", "ms", .1, 100, 20}, {"Release", "ms", 5, 600, 110},
        {"Gate", "dB", -90, -20, -72}, {"De-Esser", "%", 0, 100, 0}
    },
    std::vector<ParameterInfo>{
        {"Low Crossover", "Hz", 60, 350, 120}, {"High Crossover", "Hz", 1000, 10000, 3200},
        {"Low Threshold", "dB", -48, 0, -22}, {"Low Ratio", ":1", 1, 12, 2},
        {"Mid Threshold", "dB", -48, 0, -20}, {"Mid Ratio", ":1", 1, 12, 2},
        {"High Threshold", "dB", -48, 0, -18}, {"High Ratio", ":1", 1, 12, 1.8},
        {"Attack", "ms", .1, 100, 25}, {"Release", "ms", 5, 800, 140},
        {"Knee", "dB", 0, 18, 6}, {"Parallel", "%", 0, 100, 100}
    },
    std::vector<ParameterInfo>{
        {"Low Frequency", "Hz", 30, 400, 110}, {"Low Gain", "dB", -9, 9, 0},
        {"Mid Frequency", "Hz", 120, 12000, 1400}, {"Mid Gain", "dB", -9, 9, 0},
        {"Mid Q", "", .35, 4, 1}, {"High Frequency", "Hz", 3000, 18000, 10500},
        {"High Gain", "dB", -9, 9, 0}, {"Drive", "%", 0, 100, 8},
        {"Tape", "%", 0, 100, 0}, {"Exciter", "%", 0, 100, 0},
        {"Wet", "%", 0, 100, 100}, {"Output", "dB", -12, 12, 0}
    },
    std::vector<ParameterInfo>{
        {"Width", "%", 0, 200, 100}, {"Reverb", "%", 0, 100, 12},
        {"Decay", "s", .15, 8, 1.2}, {"Pre-delay", "ms", 0, 150, 20},
        {"Delay Mix", "%", 0, 100, 0}, {"Delay Time", "ms", 20, 700, 250},
        {"Feedback", "%", 0, 88, 22}, {"Mono Bass", "Hz", 40, 400, 120}
    },
    std::vector<ParameterInfo>{
        {"Input", "dB", -12, 12, 0}, {"Low Frequency", "Hz", 25, 300, 80},
        {"Low Gain", "dB", -6, 6, 0}, {"High Frequency", "Hz", 3000, 18000, 11000},
        {"High Gain", "dB", -6, 6, 0}, {"Width", "%", 0, 150, 100},
        {"Sample Ceiling", "dBFS", -3, -.1, -1}, {"Release", "ms", 5, 1000, 100},
        {"Drive", "%", 0, 100, 0}, {"LUFS Reference", "LUFS", -24, -7, -14}
    }
}};

std::size_t effectIndex(Effect effect) noexcept { return static_cast<std::size_t>(effect); }
} // namespace

const std::array<EffectInfo, 5>& effects() noexcept { return kEffects; }
const std::array<std::string_view, 24>& genres() noexcept { return detail::kGenreNames; }
const std::vector<ParameterInfo>& parameters(Effect effect) {
    const auto index = effectIndex(effect);
    return kParameterSets[index < kParameterSets.size() ? index : 0u];
}

void Processor::Biquad::identity() noexcept { b0 = 1.0; b1 = b2 = a1 = a2 = z1 = z2 = 0.0; }
void Processor::Biquad::reset() noexcept { z1 = z2 = 0.0; }
void Processor::Biquad::lowPass(double sr, double frequency, double q) noexcept {
    const double w = 2.0 * kPi * clampFrequency(frequency, sr) / sr;
    const double c = std::cos(w), alpha = std::sin(w) / (2.0 * std::clamp(q, .1, 18.0));
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 - c) * .5) / a0; b1 = (1.0 - c) / a0; b2 = b0;
    a1 = (-2.0 * c) / a0; a2 = (1.0 - alpha) / a0;
}
void Processor::Biquad::highPass(double sr, double frequency, double q) noexcept {
    const double w = 2.0 * kPi * clampFrequency(frequency, sr) / sr;
    const double c = std::cos(w), alpha = std::sin(w) / (2.0 * std::clamp(q, .1, 18.0));
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 + c) * .5) / a0; b1 = -(1.0 + c) / a0; b2 = b0;
    a1 = (-2.0 * c) / a0; a2 = (1.0 - alpha) / a0;
}
void Processor::Biquad::peak(double sr, double frequency, double q, double gainDb) noexcept {
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w = 2.0 * kPi * clampFrequency(frequency, sr) / sr;
    const double alpha = std::sin(w) / (2.0 * std::clamp(q, .1, 18.0)), c = std::cos(w);
    const double a0 = 1.0 + alpha / a;
    b0 = (1.0 + alpha * a) / a0; b1 = (-2.0 * c) / a0; b2 = (1.0 - alpha * a) / a0;
    a1 = (-2.0 * c) / a0; a2 = (1.0 - alpha / a) / a0;
}
void Processor::Biquad::lowShelf(double sr, double frequency, double gainDb) noexcept {
    const double a = std::pow(10.0, gainDb / 40.0), w = 2.0 * kPi * clampFrequency(frequency, sr) / sr;
    const double c = std::cos(w), s = std::sin(w), alpha = s * .5 * std::sqrt(2.0);
    const double root = 2.0 * std::sqrt(a) * alpha;
    const double a0 = (a + 1.0) + (a - 1.0) * c + root;
    b0 = a * ((a + 1.0) - (a - 1.0) * c + root) / a0;
    b1 = 2.0 * a * ((a - 1.0) - (a + 1.0) * c) / a0;
    b2 = a * ((a + 1.0) - (a - 1.0) * c - root) / a0;
    a1 = -2.0 * ((a - 1.0) + (a + 1.0) * c) / a0;
    a2 = ((a + 1.0) + (a - 1.0) * c - root) / a0;
}
void Processor::Biquad::highShelf(double sr, double frequency, double gainDb) noexcept {
    const double a = std::pow(10.0, gainDb / 40.0), w = 2.0 * kPi * clampFrequency(frequency, sr) / sr;
    const double c = std::cos(w), s = std::sin(w), alpha = s * .5 * std::sqrt(2.0);
    const double root = 2.0 * std::sqrt(a) * alpha;
    const double a0 = (a + 1.0) - (a - 1.0) * c + root;
    b0 = a * ((a + 1.0) + (a - 1.0) * c + root) / a0;
    b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * c) / a0;
    b2 = a * ((a + 1.0) + (a - 1.0) * c - root) / a0;
    a1 = 2.0 * ((a - 1.0) - (a + 1.0) * c) / a0;
    a2 = ((a + 1.0) - (a - 1.0) * c - root) / a0;
}
double Processor::Biquad::run(double input) noexcept {
    const double output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    if (!std::isfinite(output) || !std::isfinite(z1) || !std::isfinite(z2)) { reset(); return 0.0; }
    return output;
}

void Processor::Compressor::configure(double sr, double thresholdDb, double ratioValue,
                                      double attackMs, double releaseMs, double kneeDb) noexcept {
    threshold = thresholdDb; ratio = std::clamp(ratioValue, 1.0, 20.0);
    knee = std::clamp(kneeDb, 0.0, 24.0);
    attack = coefficient(sr, attackMs); release = coefficient(sr, releaseMs);
}
void Processor::Compressor::reset() noexcept { envelope = 0.0; gain = 1.0; }
void Processor::Compressor::run(double& left, double& right, double keyPeak) noexcept {
    const double detector = keyPeak >= 0.0 ? keyPeak : std::max(std::abs(left), std::abs(right));
    const double coeff = detector > envelope ? attack : release;
    envelope = coeff * envelope + (1.0 - coeff) * detector;
    const double levelDb = 20.0 * std::log10(std::max(envelope, 1.0e-10));
    const double over = levelDb - threshold;
    double reduction = 0.0;
    if (knee > 0.0 && over > -knee * .5 && over < knee * .5) {
        const double x = over + knee * .5;
        reduction = (1.0 / ratio - 1.0) * x * x / (2.0 * knee);
    } else if (over > 0.0) reduction = over * (1.0 / ratio - 1.0);
    const double target = dbToGain(reduction);
    gain = target < gain ? target : release * gain + (1.0 - release) * target;
    left *= gain; right *= gain;
}

Processor::Processor(Effect effect, std::size_t genreIndex) : effect_(effect) {
    setDefaults();
    (void)setGenre(genreIndex);
}
void Processor::setDefaults() noexcept {
    const auto& specs = parameters(effect_);
    for (std::size_t i = 0; i < kMaxParameters; ++i)
        values_[i].store(i < specs.size() ? specs[i].initial : 0.0, std::memory_order_relaxed);
}
std::string_view Processor::name() const noexcept { return kEffects[effectIndex(effect_)].name; }
double Processor::parameter(std::size_t index) const noexcept {
    return index < kMaxParameters ? values_[index].load(std::memory_order_relaxed) : 0.0;
}
bool Processor::setParameter(std::size_t index, double value) noexcept {
    const auto& specs = parameters(effect_);
    if (index >= specs.size() || !std::isfinite(value)) return false;
    values_[index].store(std::clamp(value, specs[index].minimum, specs[index].maximum), std::memory_order_relaxed);
    revision_.fetch_add(1u, std::memory_order_release);
    return true;
}
bool Processor::setGenre(std::size_t index) noexcept {
    if (index >= detail::kGenreNames.size()) return false;
    const auto apply = [this, index](const auto& presets) {
        const auto& specs = parameters(effect_);
        for (std::size_t p = 0; p < specs.size(); ++p)
            values_[p].store(std::clamp(presets[index][p], specs[p].minimum, specs[p].maximum), std::memory_order_relaxed);
    };
    switch (effect_) {
        case Effect::MixCore: apply(detail::kMixCorePresets); break;
        case Effect::GlueMax: apply(detail::kGlueMaxPresets); break;
        case Effect::ToneFlex: apply(detail::kToneFlexPresets); break;
        case Effect::SpaceX: apply(detail::kSpaceXPresets); break;
        case Effect::MasterPro: apply(detail::kMasterProPresets); break;
    }
    genreIndex_.store(index, std::memory_order_relaxed);
    revision_.fetch_add(1u, std::memory_order_release);
    return true;
}

bool Processor::prepare(unsigned sampleRate, std::size_t maxBlockFrames, std::string& error) {
    if (sampleRate < 8000u || sampleRate > 192000u || maxBlockFrames == 0u || maxBlockFrames > daw::kMaxBlockFrames) {
        error = "UTKA requires 8–192 kHz and a block size from 1 to 8192 frames.";
        return false;
    }
    sampleRate_ = sampleRate;
    maxBlockFrames_ = maxBlockFrames;
    if (effect_ == Effect::SpaceX) {
        const std::array<int, 4> delays{29, 37, 43, 53};
        for (std::size_t i = 0; i < delays.size(); ++i) {
            combL_[i].assign(std::max<std::size_t>(16u, static_cast<std::size_t>(sampleRate_) * static_cast<std::size_t>(delays[i]) / 1000u), 0.0);
            combR_[i].assign(std::max<std::size_t>(16u, static_cast<std::size_t>(sampleRate_) * static_cast<std::size_t>(delays[i] + 7) / 1000u), 0.0);
        }
        delayL_.assign(std::max<std::size_t>(256u, static_cast<std::size_t>(sampleRate_) * 3u / 4u), 0.0);
        delayR_.assign(delayL_.size(), 0.0);
        preDelayL_.assign(std::max<std::size_t>(256u, static_cast<std::size_t>(sampleRate_) / 5u), 0.0);
        preDelayR_.assign(preDelayL_.size(), 0.0);
    }
    prepared_ = true;
    configuredRevision_ = 0u;
    configureFromParameters();
    reset();
    error.clear();
    return true;
}
void Processor::configureFromParameters() noexcept {
    const double sr = static_cast<double>(sampleRate_);
    switch (effect_) {
        case Effect::MixCore:
            hpL_.highPass(sr, read(0)); hpR_.highPass(sr, read(0));
            lowL_.lowShelf(sr, read(1), read(2)); lowR_.lowShelf(sr, read(1), read(2));
            midL_.peak(sr, read(3), read(5), read(4)); midR_.peak(sr, read(3), read(5), read(4));
            highL_.highShelf(sr, read(6), read(7)); highR_.highShelf(sr, read(6), read(7));
            detectorL_.highPass(sr, 5200.0); detectorR_.highPass(sr, 5200.0);
            comp_.configure(sr, read(8), read(9), read(10), read(11), 6.0);
            gateAttack_ = coefficient(sr, 3.0); gateRelease_ = coefficient(sr, 100.0);
            deEssAttack_ = coefficient(sr, 1.5); deEssRelease_ = coefficient(sr, 75.0);
            deEssAmount_ = read(13) / 100.0;
            break;
        case Effect::GlueMax:
            lowL_.lowPass(sr, read(0)); lowR_.lowPass(sr, read(0));
            midL_.lowPass(sr, std::max(read(0) * 1.8, read(1))); midR_.lowPass(sr, std::max(read(0) * 1.8, read(1)));
            lowComp_.configure(sr, read(2), read(3), read(8), read(9), read(10));
            midComp_.configure(sr, read(4), read(5), read(8), read(9), read(10));
            highComp_.configure(sr, read(6), read(7), read(8), read(9), read(10));
            wet_ = read(11) / 100.0;
            break;
        case Effect::ToneFlex:
            lowL_.lowShelf(sr, read(0), read(1)); lowR_.lowShelf(sr, read(0), read(1));
            midL_.peak(sr, read(2), read(4), read(3)); midR_.peak(sr, read(2), read(4), read(3));
            highL_.highShelf(sr, read(5), read(6)); highR_.highShelf(sr, read(5), read(6));
            detectorL_.highPass(sr, 4800.0); detectorR_.highPass(sr, 4800.0);
            drive_ = 1.0 + read(7) * .035; tape_ = read(8) / 100.0; exciter_ = read(9) / 100.0;
            wet_ = read(10) / 100.0; outputGain_ = dbToGain(read(11));
            break;
        case Effect::SpaceX: {
            width_ = read(0) / 100.0; reverbMix_ = read(1) / 100.0; decay_ = read(2);
            preDelaySamples_ = std::clamp(std::round(read(3) * sr / 1000.0), 0.0, static_cast<double>(preDelayL_.size() - 1u));
            delayMix_ = read(4) / 100.0; delaySamples_ = std::clamp(read(5) * sr / 1000.0, 1.0, static_cast<double>(delayL_.size() - 1u));
            feedback_ = read(6) / 100.0; monoBass_ = read(7);
            lowCoefficient_ = 1.0 - std::exp(-2.0 * kPi * monoBass_ / sr);
            for (std::size_t i = 0; i < combFeedback_.size(); ++i) {
                const double seconds = static_cast<double>(combL_[i].size()) / sr;
                combFeedback_[i] = std::clamp(std::pow(10.0, -3.0 * seconds / decay_), 0.0, .92);
            }
            break;
        }
        case Effect::MasterPro:
            lowL_.lowShelf(sr, read(1), read(2)); lowR_.lowShelf(sr, read(1), read(2));
            highL_.highShelf(sr, read(3), read(4)); highR_.highShelf(sr, read(3), read(4));
            width_ = read(5) / 100.0; limiterCeiling_ = dbToGain(read(6));
            limiterRelease_ = coefficient(sr, read(7)); limiterDrive_ = 1.0 + read(8) * .04;
            widthLowL_.lowPass(sr, 120.0); widthLowR_.lowPass(sr, 120.0);
            outputGain_ = dbToGain(read(0));
            break;
    }
    configuredRevision_ = revision_.load(std::memory_order_acquire);
}
double Processor::read(std::size_t index) const noexcept {
    return index < kMaxParameters ? values_[index].load(std::memory_order_relaxed) : 0.0;
}
void Processor::processSample(double& left, double& right) noexcept {
    switch (effect_) {
        case Effect::MixCore: {
            left = highL_.run(midL_.run(lowL_.run(hpL_.run(left))));
            right = highR_.run(midR_.run(lowR_.run(hpR_.run(right))));
            comp_.run(left, right);
            const double level = std::max(std::abs(left), std::abs(right));
            const double envCoeff = level > gateEnvelope_ ? gateAttack_ : gateRelease_;
            gateEnvelope_ = envCoeff * gateEnvelope_ + (1.0 - envCoeff) * level;
            const double levelDb = 20.0 * std::log10(std::max(gateEnvelope_, 1.0e-10));
            const double gateTarget = levelDb >= read(12) ? 1.0 : dbToGain(-24.0);
            const double gateCoeff = gateTarget > gateGain_ ? gateAttack_ : gateRelease_;
            gateGain_ = gateCoeff * gateGain_ + (1.0 - gateCoeff) * gateTarget;
            left *= gateGain_; right *= gateGain_;
            if (deEssAmount_ > .0001) {
                const double hiL = detectorL_.run(left), hiR = detectorR_.run(right);
                const double detector = std::max(std::abs(hiL), std::abs(hiR));
                const double coeff = detector > deEssEnvelope_ ? deEssAttack_ : deEssRelease_;
                deEssEnvelope_ = coeff * deEssEnvelope_ + (1.0 - coeff) * detector;
                const double db = 20.0 * std::log10(std::max(1.0e-9, deEssEnvelope_));
                const double target = db > -25.0 ? dbToGain(-(deEssAmount_ * std::min(8.0, (db + 25.0) * .35))) : 1.0;
                deEssGain_ = target < deEssGain_ ? target : deEssRelease_ * deEssGain_ + (1.0 - deEssRelease_) * target;
                left -= hiL * (1.0 - deEssGain_); right -= hiR * (1.0 - deEssGain_);
            }
            break;
        }
        case Effect::GlueMax: {
            const double dryL = left, dryR = right;
            double lowL = lowL_.run(left), lowR = lowR_.run(right);
            double belowL = midL_.run(left), belowR = midR_.run(right);
            double midL = belowL - lowL, midR = belowR - lowR;
            double highL = left - belowL, highR = right - belowR;
            lowComp_.run(lowL, lowR); midComp_.run(midL, midR); highComp_.run(highL, highR);
            left = dryL + ((lowL + midL + highL) - dryL) * wet_;
            right = dryR + ((lowR + midR + highR) - dryR) * wet_;
            break;
        }
        case Effect::ToneFlex: {
            const double dryL = left, dryR = right;
            double l = highL_.run(midL_.run(lowL_.run(left)));
            double r = highR_.run(midR_.run(lowR_.run(right)));
            l = std::tanh(l * drive_) / std::max(.1, std::tanh(drive_));
            r = std::tanh(r * drive_) / std::max(.1, std::tanh(drive_));
            const double tapeL = std::tanh(l * (1.0 + tape_ * 1.7));
            const double tapeR = std::tanh(r * (1.0 + tape_ * 1.7));
            l += (tapeL - l) * tape_ * .55; r += (tapeR - r) * tape_ * .55;
            if (exciter_ > .0001) {
                l += std::tanh(detectorL_.run(l) * 2.0) * exciter_ * .14;
                r += std::tanh(detectorR_.run(r) * 2.0) * exciter_ * .14;
            }
            left = (dryL + (l - dryL) * wet_) * outputGain_;
            right = (dryR + (r - dryR) * wet_) * outputGain_;
            break;
        }
        case Effect::SpaceX: {
            const double dryL = left, dryR = right;
            lowStateL_ += lowCoefficient_ * (dryL - lowStateL_);
            lowStateR_ += lowCoefficient_ * (dryR - lowStateR_);
            const double highL = dryL - lowStateL_, highR = dryR - lowStateR_;
            const double mid = (highL + highR) * .5, side = (highL - highR) * .5 * width_;
            const double widthL = lowStateL_ + mid + side, widthR = lowStateR_ + mid - side;
            double inputL = widthL, inputR = widthR;
            const auto pre = static_cast<std::size_t>(preDelaySamples_);
            if (pre > 0u) {
                const std::size_t readAt = preDelayPos_ >= pre ? preDelayPos_ - pre : preDelayL_.size() + preDelayPos_ - pre;
                inputL = preDelayL_[readAt]; inputR = preDelayR_[readAt];
            }
            preDelayL_[preDelayPos_] = widthL; preDelayR_[preDelayPos_] = widthR;
            if (++preDelayPos_ >= preDelayL_.size()) preDelayPos_ = 0u;
            double revL = 0.0, revR = 0.0;
            for (std::size_t i = 0; i < 4u; ++i) {
                const double outL = combL_[i][combPosL_[i]], outR = combR_[i][combPosR_[i]];
                combL_[i][combPosL_[i]] = inputL + outR * combFeedback_[i];
                combR_[i][combPosR_[i]] = inputR + outL * combFeedback_[i];
                if (++combPosL_[i] >= combL_[i].size()) combPosL_[i] = 0u;
                if (++combPosR_[i] >= combR_[i].size()) combPosR_[i] = 0u;
                revL += outL; revR += outR;
            }
            revL *= .25; revR *= .25;
            const auto delay = static_cast<std::size_t>(delaySamples_);
            const std::size_t readAt = delayPos_ >= delay ? delayPos_ - delay : delayL_.size() + delayPos_ - delay;
            const double echoL = delayL_[readAt], echoR = delayR_[readAt];
            delayL_[delayPos_] = widthL + echoR * feedback_; delayR_[delayPos_] = widthR + echoL * feedback_;
            if (++delayPos_ >= delayL_.size()) delayPos_ = 0u;
            left = (widthL * (1.0 - reverbMix_) + revL * reverbMix_) * (1.0 - delayMix_) + echoL * delayMix_;
            right = (widthR * (1.0 - reverbMix_) + revR * reverbMix_) * (1.0 - delayMix_) + echoR * delayMix_;
            break;
        }
        case Effect::MasterPro: {
            left = highL_.run(lowL_.run(left * outputGain_));
            right = highR_.run(lowR_.run(right * outputGain_));
            const double mid = (left + right) * .5, side = (left - right) * .5;
            const double lowSideL = widthLowL_.run(side), lowSideR = widthLowR_.run(-side);
            const double shapedSideL = lowSideL * .08 + (side - lowSideL) * width_;
            const double shapedSideR = lowSideR * .08 + (-side - lowSideR) * width_;
            left = mid + shapedSideL; right = mid + shapedSideR;
            left *= limiterDrive_; right *= limiterDrive_;
            const double peak = std::max(std::abs(left), std::abs(right));
            const double target = peak > limiterCeiling_ * .98 ? (limiterCeiling_ * .98) / std::max(peak, kEpsilon) : 1.0;
            limiterGain_ = target < limiterGain_ ? target : limiterRelease_ * limiterGain_ + (1.0 - limiterRelease_) * target;
            left *= limiterGain_; right *= limiterGain_;
            break;
        }
    }
}

bool Processor::process(float* left, float* right, std::size_t frames) noexcept {
    if (!prepared_ || left == nullptr || right == nullptr || frames == 0u || frames > maxBlockFrames_) return false;
    if (revision_.load(std::memory_order_acquire) != configuredRevision_) configureFromParameters();
    for (std::size_t i = 0u; i < frames; ++i) {
        double l = left[i], r = right[i];
        processSample(l, r);
        if (!std::isfinite(l) || !std::isfinite(r)) { l = 0.0; r = 0.0; }
        left[i] = static_cast<float>(std::clamp(l, -16.0, 16.0));
        right[i] = static_cast<float>(std::clamp(r, -16.0, 16.0));
    }
    return true;
}
void Processor::reset() noexcept {
    hpL_.reset(); hpR_.reset(); lowL_.reset(); lowR_.reset(); midL_.reset(); midR_.reset();
    highL_.reset(); highR_.reset(); detectorL_.reset(); detectorR_.reset(); widthLowL_.reset(); widthLowR_.reset();
    comp_.reset(); lowComp_.reset(); midComp_.reset(); highComp_.reset();
    gateEnvelope_ = 0.0; gateGain_ = 1.0; deEssEnvelope_ = 0.0; deEssGain_ = 1.0; limiterGain_ = 1.0;
    lowStateL_ = lowStateR_ = 0.0;
    combPosL_.fill(0u); combPosR_.fill(0u); delayPos_ = preDelayPos_ = 0u;
    for (auto& buffer : combL_) std::fill(buffer.begin(), buffer.end(), 0.0);
    for (auto& buffer : combR_) std::fill(buffer.begin(), buffer.end(), 0.0);
    std::fill(delayL_.begin(), delayL_.end(), 0.0); std::fill(delayR_.begin(), delayR_.end(), 0.0);
    std::fill(preDelayL_.begin(), preDelayL_.end(), 0.0); std::fill(preDelayR_.begin(), preDelayR_.end(), 0.0);
}
std::size_t Processor::tailFrames() const noexcept {
    if (effect_ != Effect::SpaceX || (!reverbMix_ && !delayMix_)) return 0u;

    double tail = reverbMix_ > 0.0001 ? decay_ * static_cast<double>(sampleRate_) : 0.0;
    if (delayMix_ > 0.0001 && feedback_ > 0.001 && delaySamples_ > 1.0) {
        // Report the echo time needed to fall by 60 dB; this is calculated
        // from the active feedback and delay, not a fixed arbitrary tail.
        const double repeats = std::log(0.001) / std::log(feedback_);
        tail = std::max(tail, repeats * delaySamples_);
    }
    tail += preDelaySamples_;
    const double maximum = static_cast<double>(sampleRate_) * 60.0;
    return static_cast<std::size_t>(std::clamp(tail, 0.0, maximum));
}
std::shared_ptr<Processor> makeProcessor(Effect effect, std::size_t genreIndex) {
    return std::make_shared<Processor>(effect, genreIndex);
}

} // namespace ventu::utka
