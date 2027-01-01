#include "sound_completion.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kMinimumRms = 1.0e-9;
constexpr std::size_t kMaximumFrames = 20u * 1000u * 1000u;
constexpr std::size_t kMaximumPluginStages = 7u;
constexpr double kDcCorrectionThreshold = 0.001;
constexpr double kTruePeakToleranceDb = 0.05;

const std::vector<SoundCompletionPlugin> kCompletionPlugins{
    {"quark-confiner", "QUARK-CONFINER", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::LowEndStereo, "Keep the low-frequency foundation centered while preserving upper stereo detail."},
    {"tunneling-filter", "TUNNELING-FILTER", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::ExcessLowEnd, "Apply a restrained low-to-high tonal tilt when the low band dominates."},
    {"charm-exciter", "CHARM-EXCITER", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::MissingHighDetail, "Restore restrained upper-harmonic definition when the top band is deficient."},
    {"gluon-glue", "GLUON-GLUE", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::DynamicPeaks, "Control excessive crest with a linked, conservative bus-compression stage."},
    {"pion-punch", "PION-PUNCH", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::WeakTransients, "Add a restrained transient contour for an explicitly punch-oriented target."},
    {"string-tension", "STRING-TENSION", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::NarrowStereo, "Expand upper stereo detail while the low-frequency image remains centered."},
    {"strange-quark", "STRANGE-QUARK", SoundCompletionPluginKind::QuantumDsp,
     SoundGap::HarmonicWarmth, "Add subtle nonlinear colour for the Warm target."},
    {"true-peak-master", "TRUE-PEAK MASTER", SoundCompletionPluginKind::Mastering,
     SoundGap::TruePeak, "Run the existing linked offline true-peak limiter as the final safety stage."}
};

double toDb(double amplitude) noexcept {
    if (!std::isfinite(amplitude) || amplitude <= kMinimumRms) return -180.0;
    return 20.0 * std::log10(amplitude);
}

void hashByte(std::uint64_t& hash, std::uint8_t value) noexcept {
    hash ^= static_cast<std::uint64_t>(value);
    hash *= 1099511628211ull;
}

void hashInteger(std::uint64_t& hash, std::uint64_t value, unsigned int byteCount) noexcept {
    for (unsigned int index = 0u; index < byteCount; ++index) {
        const auto shift = index * 8u;
        hashByte(hash, static_cast<std::uint8_t>((value >> shift) & 0xffu));
    }
}

std::uint64_t fingerprint(const AudioBuffer& audio) noexcept {
    std::uint64_t hash = 14695981039346656037ull;
    hashInteger(hash, static_cast<std::uint64_t>(audio.sampleRate), 4u);
    hashInteger(hash, static_cast<std::uint64_t>(audio.channels), 4u);
    hashInteger(hash, static_cast<std::uint64_t>(audio.samples.size()), 8u);
    for (const float sample : audio.samples) {
        const auto bits = std::bit_cast<std::uint32_t>(sample);
        hashInteger(hash, static_cast<std::uint64_t>(bits), 4u);
    }
    return hash;
}

bool validProfile(const SoundCompletionProfile& profile, std::string& error) {
    const auto finite = [](double value) { return std::isfinite(value); };
    switch (profile.target) {
    case SoundTarget::Balanced:
    case SoundTarget::HeavyweightHipHop:
    case SoundTarget::Warm:
    case SoundTarget::Wide:
        break;
    default:
        error = "sound target is not supported";
        return false;
    }
    if (!finite(profile.truePeakCeilingDbtp)
        || profile.truePeakCeilingDbtp < -12.0
        || profile.truePeakCeilingDbtp > -0.1) {
        error = "true-peak ceiling must be between -12.0 and -0.1 dBTP";
        return false;
    }
    if (!finite(profile.maximumLowEndSideRatio)
        || profile.maximumLowEndSideRatio < 0.0
        || profile.maximumLowEndSideRatio > 2.0) {
        error = "low-end side ratio must be finite and between 0 and 2";
        return false;
    }
    if (!finite(profile.maximumLowToMidDb)
        || profile.maximumLowToMidDb < -30.0
        || profile.maximumLowToMidDb > 30.0
        || !finite(profile.minimumHighToMidDb)
        || profile.minimumHighToMidDb < -60.0
        || profile.minimumHighToMidDb > 20.0) {
        error = "tonal balance thresholds are outside their supported ranges";
        return false;
    }
    if (!finite(profile.maximumCrestDb)
        || !finite(profile.minimumCrestDb)
        || profile.minimumCrestDb < 0.0
        || profile.maximumCrestDb <= profile.minimumCrestDb
        || profile.maximumCrestDb > 40.0) {
        error = "crest thresholds must satisfy 0 <= minimum < maximum <= 40 dB";
        return false;
    }
    if (profile.maximumPluginStages > kMaximumPluginStages) {
        error = "maximum plugin stages exceeds the curated completion catalogue";
        return false;
    }
    if (profile.targetIntegratedLufs.has_value()
        && (!finite(*profile.targetIntegratedLufs)
            || *profile.targetIntegratedLufs < -36.0
            || *profile.targetIntegratedLufs > -5.0)) {
        error = "integrated loudness target must be between -36 and -5 LUFS";
        return false;
    }
    return true;
}

bool isCataloguedQuantumPlugin(std::string_view id) noexcept {
    const auto found = std::find_if(
        kCompletionPlugins.begin(), kCompletionPlugins.end(),
        [id](const SoundCompletionPlugin& plugin) {
            return plugin.kind == SoundCompletionPluginKind::QuantumDsp && plugin.id == id;
        });
    return found != kCompletionPlugins.end() && findQuantumAudioPlugin(id) != nullptr;
}

SoundBandMetrics analyzeBands(const AudioBuffer& audio) {
    SoundBandMetrics bands;
    if (audio.channels != 1 && audio.channels != 2) return bands;

    const auto channels = static_cast<std::size_t>(audio.channels);
    const auto frames = audio.samples.size() / channels;
    if (frames == 0u) return bands;

    const double sampleRate = static_cast<double>(audio.sampleRate);
    const double lowCutoff = std::min(150.0, sampleRate * 0.08);
    const double upperCutoff = std::min(5000.0, sampleRate * 0.40);
    const double lowCoefficient = 1.0 - std::exp(-2.0 * kPi * lowCutoff / sampleRate);
    const double upperCoefficient = 1.0 - std::exp(-2.0 * kPi * upperCutoff / sampleRate);

    std::array<double, 2> lowState{0.0, 0.0};
    std::array<double, 2> upperState{0.0, 0.0};
    double lowEnergy = 0.0;
    double midEnergy = 0.0;
    double highEnergy = 0.0;
    double lowSideEnergy = 0.0;
    double lowMidEnergy = 0.0;
    double stereoSideEnergy = 0.0;
    double stereoMidEnergy = 0.0;

    for (std::size_t frame = 0u; frame < frames; ++frame) {
        std::array<double, 2> lowFrame{0.0, 0.0};
        std::array<double, 2> inputFrame{0.0, 0.0};

        for (std::size_t channel = 0u; channel < channels; ++channel) {
            const double input = static_cast<double>(audio.samples[frame * channels + channel]);
            lowState[channel] += lowCoefficient * (input - lowState[channel]);
            upperState[channel] += upperCoefficient * (input - upperState[channel]);
            const double low = lowState[channel];
            const double upper = upperState[channel];
            const double middle = upper - low;
            const double high = input - upper;

            lowFrame[channel] = low;
            inputFrame[channel] = input;
            lowEnergy += low * low;
            midEnergy += middle * middle;
            highEnergy += high * high;
        }

        if (channels == 2u) {
            const double lowMid = (lowFrame[0] + lowFrame[1]) * 0.5;
            const double lowSide = (lowFrame[0] - lowFrame[1]) * 0.5;
            const double fullMid = (inputFrame[0] + inputFrame[1]) * 0.5;
            const double fullSide = (inputFrame[0] - inputFrame[1]) * 0.5;
            lowMidEnergy += lowMid * lowMid;
            lowSideEnergy += lowSide * lowSide;
            stereoMidEnergy += fullMid * fullMid;
            stereoSideEnergy += fullSide * fullSide;
        }
    }

    const double sampleCount = static_cast<double>(frames * channels);
    const double frameCount = static_cast<double>(frames);
    bands.lowRms = std::sqrt(lowEnergy / sampleCount);
    bands.midRms = std::sqrt(midEnergy / sampleCount);
    bands.highRms = std::sqrt(highEnergy / sampleCount);
    bands.lowToMidDb = toDb(bands.lowRms / std::max(bands.midRms, kMinimumRms));
    bands.highToMidDb = toDb(bands.highRms / std::max(bands.midRms, kMinimumRms));

    if (channels == 2u) {
        const double lowMidRms = std::sqrt(lowMidEnergy / frameCount);
        const double stereoMidRms = std::sqrt(stereoMidEnergy / frameCount);
        bands.lowSideRms = std::sqrt(lowSideEnergy / frameCount);
        bands.lowSideToMidRatio = bands.lowSideRms / std::max(lowMidRms, kMinimumRms);
        bands.stereoSideToMidRatio = std::sqrt(stereoSideEnergy / frameCount)
            / std::max(stereoMidRms, kMinimumRms);
    }

    bands.valid = std::isfinite(bands.lowRms)
        && std::isfinite(bands.midRms)
        && std::isfinite(bands.highRms)
        && std::isfinite(bands.lowToMidDb)
        && std::isfinite(bands.highToMidDb)
        && std::isfinite(bands.lowSideToMidRatio)
        && std::isfinite(bands.stereoSideToMidRatio);
    return bands;
}

bool sameParameters(const QuantumAudioParameters& left,
                    const QuantumAudioParameters& right) noexcept {
    return left.amount == right.amount && left.tone == right.tone
        && left.rate == right.rate && left.mix == right.mix;
}

bool sameMasteringOptions(const MasteringOptions& left,
                          const MasteringOptions& right) noexcept {
    return left.enabled == right.enabled
        && left.removeDc == right.removeDc
        && left.highPassHz == right.highPassHz
        && left.inputGainDb == right.inputGainDb
        && left.ceilingDbtp == right.ceilingDbtp
        && left.lookaheadMs == right.lookaheadMs
        && left.releaseMs == right.releaseMs
        && left.oversampling == right.oversampling;
}

bool samePlanOperations(const SoundCompletionPlan& supplied,
                        const SoundCompletionPlan& expected) noexcept {
    if (supplied.target != expected.target
        || supplied.sourceFingerprint != expected.sourceFingerprint
        || supplied.masteringRequired != expected.masteringRequired
        || supplied.plugins.size() != expected.plugins.size()
        || !sameMasteringOptions(supplied.masteringOptions, expected.masteringOptions)) {
        return false;
    }

    for (std::size_t index = 0u; index < supplied.plugins.size(); ++index) {
        const auto& requested = supplied.plugins[index];
        const auto& selected = expected.plugins[index];
        if (requested.pluginId != selected.pluginId
            || requested.addresses != selected.addresses
            || requested.reason != selected.reason
            || !sameParameters(requested.parameters, selected.parameters)) {
            return false;
        }
    }
    return true;
}

void addStep(std::vector<SoundCompletionStep>& steps, std::string_view id,
             QuantumAudioParameters parameters, SoundGap gap, std::string reason) {
    if (!isCataloguedQuantumPlugin(id)) return;
    const auto duplicate = std::find_if(
        steps.begin(), steps.end(),
        [id](const SoundCompletionStep& step) { return step.pluginId == id; });
    if (duplicate != steps.end()) return;

    steps.push_back({std::string(id), parameters, gap, std::move(reason)});
}

} // namespace

const std::vector<SoundCompletionPlugin>& soundCompletionPluginCatalog() noexcept {
    return kCompletionPlugins;
}

std::string_view soundTargetName(SoundTarget target) noexcept {
    switch (target) {
    case SoundTarget::Balanced: return "Balanced";
    case SoundTarget::HeavyweightHipHop: return "Heavyweight Hip-Hop";
    case SoundTarget::Warm: return "Warm";
    case SoundTarget::Wide: return "Wide";
    }
    return "Unknown";
}

SoundCompletionProfile makeSoundCompletionProfile(SoundTarget target) {
    SoundCompletionProfile profile;
    profile.target = target;

    switch (target) {
    case SoundTarget::Balanced:
        profile.maximumLowEndSideRatio = 0.18;
        profile.maximumLowToMidDb = 10.0;
        profile.minimumHighToMidDb = -25.0;
        profile.maximumCrestDb = 16.0;
        profile.minimumCrestDb = 4.0;
        profile.maximumPluginStages = 3u;
        break;
    case SoundTarget::HeavyweightHipHop:
        profile.maximumLowEndSideRatio = 0.12;
        profile.maximumLowToMidDb = 7.0;
        profile.minimumHighToMidDb = -22.0;
        profile.maximumCrestDb = 13.5;
        profile.minimumCrestDb = 5.5;
        profile.maximumPluginStages = 4u;
        break;
    case SoundTarget::Warm:
        profile.maximumLowEndSideRatio = 0.15;
        profile.maximumLowToMidDb = 8.0;
        profile.minimumHighToMidDb = -24.0;
        profile.maximumCrestDb = 14.0;
        profile.minimumCrestDb = 4.5;
        profile.maximumPluginStages = 5u;
        break;
    case SoundTarget::Wide:
        profile.maximumLowEndSideRatio = 0.10;
        profile.maximumLowToMidDb = 8.0;
        profile.minimumHighToMidDb = -22.0;
        profile.maximumCrestDb = 14.0;
        profile.minimumCrestDb = 5.0;
        profile.maximumPluginStages = 4u;
        break;
    }
    return profile;
}

SoundCompletionAnalysis analyzeSoundForCompletion(const AudioBuffer& audio) {
    SoundCompletionAnalysis analysis;

    if (audio.sampleRate < 8000 || audio.sampleRate > 192000) {
        analysis.error = "sound completion supports sample rates from 8000 to 192000 Hz";
        return analysis;
    }
    if ((audio.channels != 1 && audio.channels != 2) || audio.samples.empty()) {
        analysis.error = "sound completion requires a non-empty mono or stereo buffer";
        return analysis;
    }
    const auto channels = static_cast<std::size_t>(audio.channels);
    if (audio.samples.size() % channels != 0u) {
        analysis.error = "audio buffer must contain complete interleaved frames";
        return analysis;
    }
    const auto frames = audio.samples.size() / channels;
    if (frames == 0u || frames > kMaximumFrames) {
        analysis.error = "audio buffer is outside the 20000000-frame completion limit";
        return analysis;
    }

    analysis.diagnostics = analyzeAudio(audio);
    if (!analysis.diagnostics.valid) {
        analysis.error = analysis.diagnostics.message;
        return analysis;
    }

    analysis.statistics = measure(audio);
    if (!std::isfinite(analysis.statistics.peak)
        || !std::isfinite(analysis.statistics.rms)
        || !std::isfinite(analysis.statistics.crestDb)) {
        analysis.error = "audio statistics contain a non-finite measurement";
        return analysis;
    }

    analysis.bands = analyzeBands(audio);
    if (!analysis.bands.valid) {
        analysis.error = "band analysis could not produce finite measurements";
        return analysis;
    }

    analysis.loudness = analyzeIntegratedLoudness(audio);

    MasteringOptions peakProbeOptions;
    peakProbeOptions.enabled = false;
    peakProbeOptions.removeDc = false;
    peakProbeOptions.highPassHz = 0;
    AudioBuffer peakProbe = audio;
    const auto peakProbeReport = masterAudio(peakProbe, peakProbeOptions);
    if (!peakProbeReport.valid || !std::isfinite(peakProbeReport.inputTruePeakDbtp)) {
        analysis.error = "true-peak measurement failed: " + peakProbeReport.message;
        return analysis;
    }

    analysis.truePeakDbtp = peakProbeReport.inputTruePeakDbtp;
    analysis.truePeakMeasured = true;
    analysis.sourceFingerprint = fingerprint(audio);
    analysis.valid = true;

    if (analysis.diagnostics.clippedSamples > 0u) {
        analysis.warnings.push_back(
            "Source clipping is present; peak limiting can contain output peaks but cannot reconstruct clipped waveform detail.");
    }
    if (analysis.diagnostics.stereoCorrelationValid
        && analysis.diagnostics.stereoCorrelation < -0.20) {
        analysis.warnings.push_back(
            "The stereo signal is strongly anti-correlated; automatic widening is disabled and phase compatibility needs listening review.");
    }
    if (!analysis.loudness.integratedLufs.has_value()) {
        analysis.warnings.push_back(
            "Integrated LUFS is unavailable for this buffer; loudness targeting will be skipped.");
    }
    return analysis;
}

SoundCompletionPlan buildSoundCompletionPlan(
    const AudioBuffer& audio,
    const SoundCompletionProfile& profile
) {
    SoundCompletionPlan plan;
    plan.target = profile.target;
    plan.profile = profile;

    std::string profileError;
    if (!validProfile(profile, profileError)) {
        plan.error = profileError;
        return plan;
    }

    plan.before = analyzeSoundForCompletion(audio);
    if (!plan.before.valid) {
        plan.error = plan.before.error;
        return plan;
    }
    plan.sourceFingerprint = plan.before.sourceFingerprint;
    plan.warnings = plan.before.warnings;

    const bool audible = !plan.before.diagnostics.silent;
    const bool stereo = audio.channels == 2;
    const auto& bands = plan.before.bands;
    const double crest = plan.before.statistics.crestDb;

    if (audible && stereo
        && bands.lowSideToMidRatio > profile.maximumLowEndSideRatio) {
        addStep(plan.plugins, "quark-confiner", {0.46, 0.25, 0.15, 0.62},
                SoundGap::LowEndStereo,
                "Low-frequency side energy is above the selected profile boundary.");
    }

    if (audible && bands.lowToMidDb > profile.maximumLowToMidDb) {
        addStep(plan.plugins, "tunneling-filter", {0.18, 0.35, 0.20, 0.28},
                SoundGap::ExcessLowEnd,
                "The measured low band dominates the mid band; a restrained low-to-high tilt is proposed.");
    }

    if (audible && bands.highToMidDb < profile.minimumHighToMidDb) {
        addStep(plan.plugins, "charm-exciter", {0.14, 0.72, 0.20, 0.20},
                SoundGap::MissingHighDetail,
                "The measured upper band is below the selected profile boundary; a subtle harmonic exciter is proposed.");
    }

    if (audible && crest > profile.maximumCrestDb) {
        addStep(plan.plugins, "gluon-glue", {0.28, 0.50, 0.28, 0.34},
                SoundGap::DynamicPeaks,
                "Crest factor exceeds the selected target; conservative linked bus glue is proposed.");
    } else if (audible && profile.target == SoundTarget::HeavyweightHipHop
               && crest < profile.minimumCrestDb) {
        addStep(plan.plugins, "pion-punch", {0.16, 0.38, 0.15, 0.22},
                SoundGap::WeakTransients,
                "The punch-oriented target has a low crest factor; a restrained transient stage is proposed.");
    }

    if (audible && profile.target == SoundTarget::Warm) {
        addStep(plan.plugins, "strange-quark", {0.12, 0.70, 0.18, 0.16},
                SoundGap::HarmonicWarmth,
                "The Warm target explicitly requests subtle harmonic colour.");
    }

    if (audible && stereo && profile.target == SoundTarget::Wide
        && bands.stereoSideToMidRatio < 0.12
        && (!plan.before.diagnostics.stereoCorrelationValid
            || plan.before.diagnostics.stereoCorrelation > -0.20)) {
        addStep(plan.plugins, "string-tension", {0.16, 0.46, 0.16, 0.24},
                SoundGap::NarrowStereo,
                "The Wide target requests upper stereo detail and the measured side-to-mid ratio is low.");
    }

    if (plan.plugins.size() > profile.maximumPluginStages) {
        plan.plugins.resize(profile.maximumPluginStages);
        plan.warnings.push_back(
            "The selected plugin count was limited by the profile's maximumPluginStages setting.");
    }

    const bool dcNeedsCorrection = profile.correctDcOffset
        && std::abs(plan.before.diagnostics.dcOffset) > kDcCorrectionThreshold;
    const bool truePeakNeedsProtection = profile.protectTruePeak
        && plan.before.truePeakDbtp > profile.truePeakCeilingDbtp + kTruePeakToleranceDb;
    double targetGainDb = 0.0;
    if (profile.targetIntegratedLufs.has_value()
        && plan.before.loudness.integratedLufs.has_value()) {
        targetGainDb = std::clamp(
            *profile.targetIntegratedLufs - *plan.before.loudness.integratedLufs,
            -6.0, 6.0);
        if (plan.before.diagnostics.clippedSamples > 0u && targetGainDb > 0.0) {
            targetGainDb = 0.0;
            plan.warnings.push_back(
                "Positive loudness gain was suppressed because the source already contains clipped samples.");
        }
        if (std::abs(targetGainDb) < 0.15) targetGainDb = 0.0;
    }

    plan.masteringRequired = !plan.plugins.empty()
        || dcNeedsCorrection || truePeakNeedsProtection
        || std::abs(targetGainDb) > 0.0;
    if (plan.masteringRequired) {
        plan.masteringOptions.enabled = true;
        plan.masteringOptions.removeDc = dcNeedsCorrection;
        plan.masteringOptions.highPassHz = 0;
        plan.masteringOptions.inputGainDb = targetGainDb;
        plan.masteringOptions.ceilingDbtp = profile.truePeakCeilingDbtp;
    }

    if (plan.plugins.empty() && !plan.masteringRequired) {
        plan.warnings.push_back(
            "No measurable gap crossed the selected profile thresholds; the source will remain unchanged.");
    }
    plan.valid = true;
    return plan;
}

SoundCompletionReport applySoundCompletion(
    const SoundCompletionPlan& plan,
    AudioBuffer& audio
) {
    SoundCompletionReport report;

    if (!plan.valid) {
        report.message = plan.error.empty() ? "sound completion plan is invalid" : plan.error;
        return report;
    }

    std::string profileError;
    if (!validProfile(plan.profile, profileError)) {
        report.message = "sound completion profile is invalid: " + profileError;
        return report;
    }
    if (plan.plugins.size() > plan.profile.maximumPluginStages
        || plan.plugins.size() > kMaximumPluginStages) {
        report.message = "sound completion plan exceeds the profile's plugin-stage limit";
        return report;
    }
    if (fingerprint(audio) != plan.sourceFingerprint) {
        report.message = "sound completion plan is stale; the source buffer changed after analysis";
        return report;
    }

    // Rebuild the proposal from current samples and the reviewed profile. This
    // prevents a modified plan object from smuggling in different settings or
    // processors between preview and execution.
    const auto expectedPlan = buildSoundCompletionPlan(audio, plan.profile);
    if (!expectedPlan.valid) {
        report.message = "sound completion plan could not be revalidated: " + expectedPlan.error;
        return report;
    }
    if (!samePlanOperations(plan, expectedPlan)) {
        report.message = "sound completion plan no longer matches the deterministic proposal";
        return report;
    }
    report.before = expectedPlan.before;
    report.warnings = expectedPlan.warnings;

    std::vector<QuantumAudioChainStep> chain;
    chain.reserve(expectedPlan.plugins.size());
    for (const auto& step : expectedPlan.plugins) {
        if (!isCataloguedQuantumPlugin(step.pluginId)) {
            report.message = "plan references a plugin outside the trusted completion catalogue: "
                + step.pluginId;
            return report;
        }
        chain.push_back({step.pluginId, step.parameters});
    }

    AudioBuffer candidate = audio;
    if (!chain.empty()) {
        const auto chainReport = processQuantumAudioChain(chain, candidate);
        if (!chainReport.success) {
            report.message = chainReport.message;
            return report;
        }
        report.appliedPluginIds = chainReport.processedPluginIds;
    }

    if (expectedPlan.masteringRequired) {
        auto options = expectedPlan.masteringOptions;
        options.enabled = true;
        report.mastering = masterAudio(candidate, options);
        if (!report.mastering.valid) {
            report.message = "final mastering stage failed: " + report.mastering.message;
            return report;
        }
        report.masteringApplied = report.mastering.processed;
    }

    report.after = analyzeSoundForCompletion(candidate);
    if (!report.after.valid) {
        report.message = "post-processing analysis failed: " + report.after.error;
        return report;
    }

    report.changed = !report.appliedPluginIds.empty() || report.masteringApplied;
    if (report.changed) audio = std::move(candidate);
    report.success = true;
    report.message = report.changed
        ? "Sound completion applied and committed."
        : "No processing was required; the source buffer was preserved.";
    report.warnings.insert(
        report.warnings.end(),
        report.after.warnings.begin(),
        report.after.warnings.end());
    return report;
}

SoundCompletionReport autoCompleteSound(
    AudioBuffer& audio,
    const SoundCompletionProfile& profile
) {
    const auto plan = buildSoundCompletionPlan(audio, profile);
    return applySoundCompletion(plan, audio);
}

} // namespace ventu
