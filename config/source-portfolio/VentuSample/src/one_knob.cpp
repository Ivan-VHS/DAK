#include "one_knob.hpp"

#include "audio_loudness.hpp"
#include "mastering.hpp"
#include "stereo_phase.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace ventu {
namespace {
constexpr std::size_t kMaxFrames = 20'000'000;
struct Profile {
    const char* name;
    double bass, air, presence, threshold, ratio, attackMs, releaseMs;
    double transient, drive, width;
    int highPass;
};
constexpr std::array<Profile, 6> kProfiles{{
    {"Mix Glue",       -0.4, 0.5,  0.2, -18.0, 2.2, 18.0, 130.0, 0.03, 0.10, 0.06, 22},
    {"Drum Punch",      1.0, 0.8,  0.4, -16.0, 2.0, 24.0, 110.0, 0.30, 0.18, 0.08, 24},
    {"Bass Control",   -0.3,-0.2, -0.2, -20.0, 3.0, 12.0, 160.0,-0.05, 0.15,-0.03, 25},
    {"Vocal Presence", -0.8, 0.8,  0.8, -19.0, 2.5,  9.0, 115.0, 0.02, 0.07, 0.04, 70},
    {"Sample Polish",  -0.2, 1.0,  0.3, -19.0, 2.1, 16.0, 145.0, 0.10, 0.20, 0.12, 28},
    {"Master Finish",   0.0, 0.5,  0.1, -17.0, 1.8, 26.0, 180.0,-0.02, 0.09, 0.06, 22}
}};
double dbToGain(double db) { return std::pow(10.0, db / 20.0); }
double toDb(double value) { return 20.0 * std::log10(std::max(value, 1.0e-12)); }
double peakOf(const AudioBuffer& audio) {
    double peak = 0.0;
    for (float value : audio.samples) peak = std::max(peak, std::abs(static_cast<double>(value)));
    return peak;
}
double integrated(const AudioBuffer& audio, bool& available) {
    const auto result = analyzeIntegratedLoudness(audio);
    available = result.valid && result.integratedLufs.has_value();
    return available ? *result.integratedLufs : -240.0;
}
bool validateAudio(const AudioBuffer& audio, const OneKnobOptions& options, std::string& error) {
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000) error = "sample rate must be 8000..192000 Hz";
    else if (audio.channels != 1 && audio.channels != 2) error = "ONE accepts mono or stereo PCM";
    else if (audio.samples.empty() || audio.samples.size() % static_cast<std::size_t>(audio.channels))
        error = "audio must contain complete non-empty frames";
    else if (audio.frames() > kMaxFrames) error = "audio exceeds the 20000000-frame limit";
    else if (options.amount < 0 || options.amount > 100) error = "ONE amount must be 0..100";
    else if (static_cast<std::size_t>(options.profile) >= kProfiles.size()) error = "unknown ONE profile";
    else if (!std::isfinite(options.targetLufs) || options.targetLufs < -24.0 || options.targetLufs > -8.0)
        error = "target loudness must be -24..-8 LUFS";
    else if (!std::isfinite(options.truePeakCeilingDbtp) ||
             options.truePeakCeilingDbtp < -6.0 || options.truePeakCeilingDbtp > -0.1)
        error = "true-peak ceiling must be -6..-0.1 dBTP";
    else {
        for (float sample : audio.samples) if (!std::isfinite(sample)) {
            error = "audio contains a non-finite sample";
            return false;
        }
        return true;
    }
    return false;
}
void shapeToneAndTransients(AudioBuffer& audio, const Profile& p, double amount, double& transientDb) {
    const auto channels = static_cast<std::size_t>(audio.channels);
    const double rate = static_cast<double>(audio.sampleRate);
    const double lowA = 1.0 - std::exp(-2.0 * std::numbers::pi * 180.0 / rate);
    const double bodyA = 1.0 - std::exp(-2.0 * std::numbers::pi * 160.0 / rate);
    const double airA = 1.0 - std::exp(-2.0 * std::numbers::pi * 7200.0 / rate);
    std::array<double, 2> low{}, body{}, air{};
    double maxRatio = 1.0;
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        for (std::size_t ch = 0; ch < channels; ++ch) {
            const auto index = frame * channels + ch;
            const double x = audio.samples[index];
            low[ch] += lowA * (x - low[ch]);
            body[ch] += bodyA * (x - body[ch]);
            air[ch] += airA * (x - air[ch]);
            const double lowBand = low[ch];
            const double highBand = x - air[ch];
            const double midBand = x - lowBand - highBand;
            const double tone = lowBand * dbToGain(p.bass * amount) + midBand +
                                highBand * dbToGain(p.air * amount) +
                                midBand * (dbToGain(p.presence * amount) - 1.0) * 0.18;
            const double transient = tone - body[ch];
            const double shaped = body[ch] + transient * (1.0 + p.transient * amount);
            maxRatio = std::max(maxRatio, std::abs(shaped) / std::max(std::abs(tone), 1.0e-9));
            audio.samples[index] = static_cast<float>(shaped);
        }
    }
    transientDb = std::max(0.0, toDb(maxRatio));
}
double compressLinked(AudioBuffer& audio, const Profile& p, double amount) {
    if (amount <= 0.0) return 0.0;
    const auto channels = static_cast<std::size_t>(audio.channels);
    const double rate = static_cast<double>(audio.sampleRate);
    const double threshold = p.threshold - 2.0 * amount;
    const double ratio = 1.0 + (p.ratio - 1.0) * amount;
    const double attack = std::exp(-1.0 / (std::max(1.0, p.attackMs) * 0.001 * rate));
    const double release = std::exp(-1.0 / (std::max(10.0, p.releaseMs) * 0.001 * rate));
    double envelope = 0.0, minGain = 1.0;
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        double square = 0.0;
        for (std::size_t ch = 0; ch < channels; ++ch) {
            const double x = audio.samples[frame * channels + ch];
            square += x * x;
        }
        const double detector = std::sqrt(square / static_cast<double>(channels));
        const double coefficient = detector > envelope ? attack : release;
        envelope = coefficient * envelope + (1.0 - coefficient) * detector;
        const double level = toDb(envelope);
        const double over = level - threshold;
        const double reduction = over > 0.0 ? over * (1.0 - 1.0 / ratio) : 0.0;
        const double gain = dbToGain(-reduction);
        minGain = std::min(minGain, gain);
        for (std::size_t ch = 0; ch < channels; ++ch)
            audio.samples[frame * channels + ch] =
                static_cast<float>(static_cast<double>(audio.samples[frame * channels + ch]) * gain);
    }
    return -toDb(minGain);
}
void saturate(AudioBuffer& audio, const Profile& p, double amount) {
    const double wet = std::clamp(p.drive * amount, 0.0, 0.32);
    if (wet <= 1.0e-6) return;
    const double drive = 1.0 + amount * (1.5 + p.drive * 3.0);
    const double norm = std::tanh(drive);
    for (float& sample : audio.samples) {
        const double x = sample;
        sample = static_cast<float>(x * (1.0 - wet) + (std::tanh(x * drive) / norm) * wet);
    }
}
void stereoWidth(AudioBuffer& audio, const Profile& p, double amount) {
    if (audio.channels != 2 || amount <= 0.0) return;
    const double width = 1.0 + p.width * amount;
    const double bassSide = 1.0 - 0.18 * amount;
    const double alpha = 1.0 - std::exp(-2.0 * std::numbers::pi * 120.0 / static_cast<double>(audio.sampleRate));
    double lowSide = 0.0;
    for (std::size_t i = 0; i + 1 < audio.samples.size(); i += 2) {
        const double left = audio.samples[i], right = audio.samples[i + 1];
        const double mid = (left + right) * 0.5;
        const double side = (left - right) * 0.5;
        lowSide += alpha * (side - lowSide);
        const double shapedSide = lowSide * bassSide + (side - lowSide) * width;
        audio.samples[i] = static_cast<float>(mid + shapedSide);
        audio.samples[i + 1] = static_cast<float>(mid - shapedSide);
    }
}
} // namespace

const char* oneKnobProfileName(OneKnobProfile profile) noexcept {
    const auto index = static_cast<std::size_t>(profile);
    return index < kProfiles.size() ? kProfiles[index].name : "Unknown";
}

OneKnobMixReport mixOneKnobStems(const std::vector<OneKnobStem>& stems, AudioBuffer& output) {
    OneKnobMixReport report;
    if (stems.empty() || stems.size() > 64) { report.message = "mix must contain 1..64 stems"; return report; }
    const int rate = stems.front().audio.sampleRate;
    if (rate < 8000 || rate > 192000) { report.message = "invalid stem sample rate"; return report; }
    bool hasSolo = false;
    std::size_t frames = 0;
    for (const auto& stem : stems) {
        ++report.sourceCount;
        const auto& audio = stem.audio;
        if (audio.sampleRate != rate || (audio.channels != 1 && audio.channels != 2) ||
            audio.samples.empty() || audio.samples.size() % static_cast<std::size_t>(audio.channels)) {
            report.message = "stems must be non-empty mono/stereo PCM at one sample rate"; return report;
        }
        if (!std::isfinite(stem.gainDb) || stem.gainDb < -60 || stem.gainDb > 12 ||
            !std::isfinite(stem.pan) || stem.pan < -1 || stem.pan > 1 ||
            stem.startFrame > kMaxFrames || audio.frames() > kMaxFrames - stem.startFrame) {
            report.message = "stem gain, pan or placement is out of range"; return report;
        }
        for (float sample : audio.samples) if (!std::isfinite(sample)) {
            report.message = "stem contains a non-finite sample"; return report;
        }
        if (stem.mute) ++report.mutedStemCount;
        hasSolo = hasSolo || (!stem.mute && stem.solo);
    }
    for (const auto& stem : stems) if (!stem.mute && (!hasSolo || stem.solo)) {
        ++report.activeStemCount;
        frames = std::max(frames, stem.startFrame + stem.audio.frames());
    }
    if (!report.activeStemCount || !frames || frames > kMaxFrames) {
        report.message = "no active stems or mix duration exceeds limit"; return report;
    }
    AudioBuffer mixed;
    mixed.sampleRate = rate;
    mixed.channels = 2;
    mixed.samples.assign(frames * 2, 0.0F);
    for (const auto& stem : stems) {
        if (stem.mute || (hasSolo && !stem.solo)) continue;
        const auto channels = static_cast<std::size_t>(stem.audio.channels);
        const double gain = dbToGain(stem.gainDb);
        const double monoL = std::sqrt((1.0 - stem.pan) * 0.5);
        const double monoR = std::sqrt((1.0 + stem.pan) * 0.5);
        const double leftPan = stem.pan < 0 ? 1.0 : std::cos(stem.pan * std::numbers::pi * 0.5);
        const double rightPan = stem.pan > 0 ? 1.0 : std::cos(stem.pan * std::numbers::pi * 0.5);
        for (std::size_t frame = 0; frame < stem.audio.frames(); ++frame) {
            const auto si = frame * channels;
            const auto di = (stem.startFrame + frame) * 2;
            const double left = stem.audio.samples[si];
            const double right = channels == 2 ? stem.audio.samples[si + 1] : left;
            mixed.samples[di] += static_cast<float>(left * gain * (channels == 1 ? monoL : leftPan));
            mixed.samples[di + 1] += static_cast<float>(right * gain * (channels == 1 ? monoR : rightPan));
        }
    }
    for (float sample : mixed.samples) {
        if (!std::isfinite(sample)) { report.message = "stem sum overflowed"; return report; }
        report.outputSamplePeak = std::max(report.outputSamplePeak, std::abs(static_cast<double>(sample)));
    }
    report.outputFrames = frames;
    report.valid = true;
    report.message = "offline stem mix complete";
    output = std::move(mixed);
    return report;
}

OneKnobReport processOneKnobMix(const std::vector<OneKnobStem>& stems, AudioBuffer& output,
                                const OneKnobOptions& options, OneKnobMixReport* mixReport) {
    AudioBuffer mixed;
    const auto mix = mixOneKnobStems(stems, mixed);
    if (mixReport) *mixReport = mix;
    OneKnobReport report;
    if (!mix.valid) { report.message = "ONE stem mix failed: " + mix.message; return report; }
    report = processOneKnob(mixed, options);
    report.sourceCount = mix.sourceCount;
    report.activeStemCount = mix.activeStemCount;
    report.mutedStemCount = mix.mutedStemCount;
    if (report.valid) output = std::move(mixed);
    return report;
}

OneKnobReport processOneKnob(AudioBuffer& audio, const OneKnobOptions& options) {
    OneKnobReport report;
    if (!validateAudio(audio, options, report.message)) return report;
    const auto& profile = kProfiles[static_cast<std::size_t>(options.profile)];
    report.frames = audio.frames();
    report.profileName = profile.name;
    report.inputSamplePeak = peakOf(audio);
    report.inputLufs = integrated(audio, report.inputLufsAvailable);
    const auto beforePhase = analyzeStereoPhase(audio);
    report.stereoCorrelationAvailable = beforePhase.valid && beforePhase.windowsAnalyzed > 0;
    if (report.stereoCorrelationAvailable) report.inputStereoCorrelation = beforePhase.meanCorrelation;
    if (options.amount == 0) {
        MasteringOptions analysis;
        analysis.enabled = false;
        const auto measured = masterAudio(audio, analysis);
        if (!measured.valid) { report.message = measured.message; return report; }
        report.outputSamplePeak = measured.outputSamplePeak;
        report.outputTruePeakDbtp = measured.outputTruePeakDbtp;
        report.outputLufs = report.inputLufs;
        report.outputLufsAvailable = report.inputLufsAvailable;
        report.valid = true;
        report.message = "ONE bypassed; source unchanged";
        return report;
    }

    AudioBuffer work = audio;
    const double amount = static_cast<double>(options.amount) / 100.0;
    shapeToneAndTransients(work, profile, amount, report.transientLiftDb);
    report.compressorGainReductionDb = compressLinked(work, profile, amount);
    saturate(work, profile, amount);
    stereoWidth(work, profile, amount);

    bool loudnessAvailable = false;
    const double currentLufs = integrated(work, loudnessAvailable);
    const double loudnessGain = options.loudnessMatch && loudnessAvailable
        ? std::clamp(options.targetLufs - currentLufs, -12.0, 8.0) : 0.0;
    MasteringOptions master;
    master.enabled = true;
    master.removeDc = true;
    master.highPassHz = static_cast<int>(std::lround(profile.highPass * (0.55 + amount * 0.45)));
    master.inputGainDb = loudnessGain;
    master.ceilingDbtp = options.truePeakCeilingDbtp;
    master.lookaheadMs = 5.0;
    master.releaseMs = profile.releaseMs;
    master.oversampling = 4;
    const auto mastered = masterAudio(work, master);
    if (!mastered.valid) { report.message = "mastering stage failed: " + mastered.message; return report; }
    for (float sample : work.samples) if (!std::isfinite(sample)) {
        report.message = "ONE produced a non-finite sample"; return report;
    }
    report.outputSamplePeak = mastered.outputSamplePeak;
    report.outputTruePeakDbtp = mastered.outputTruePeakDbtp;
    report.limiterGainReductionDb = mastered.maxGainReductionDb;
    report.loudnessGainAppliedDb = loudnessGain;
    report.outputLufs = integrated(work, report.outputLufsAvailable);
    const auto afterPhase = analyzeStereoPhase(work);
    if (report.stereoCorrelationAvailable && afterPhase.valid && afterPhase.windowsAnalyzed)
        report.outputStereoCorrelation = afterPhase.meanCorrelation;
    else report.stereoCorrelationAvailable = false;
    audio.samples = std::move(work.samples);
    report.valid = true;
    report.processed = true;
    report.message = "ONE processing complete";
    return report;
}
} // namespace ventu