#include "sound_completion.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer lowEndSideFixture() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u;
    audio.samples.resize(frames * 2u);

    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / audio.sampleRate;
        const double low = 0.28 * std::sin(2.0 * 3.14159265358979323846 * 55.0 * time);
        const double mid = 0.08 * std::sin(2.0 * 3.14159265358979323846 * 750.0 * time);
        const double high = 0.004 * std::sin(2.0 * 3.14159265358979323846 * 9000.0 * time);
        audio.samples[frame * 2u] = static_cast<float>(low + mid + high);
        audio.samples[frame * 2u + 1u] = static_cast<float>(-low + mid + high);
    }
    return audio;
}

ventu::AudioBuffer correlatedStereoFixture() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u;
    audio.samples.resize(frames * 2u);

    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / audio.sampleRate;
        const double sample = 0.18 * std::sin(2.0 * 3.14159265358979323846 * 220.0 * time)
            + 0.14 * std::sin(2.0 * 3.14159265358979323846 * 1100.0 * time)
            + 0.04 * std::sin(2.0 * 3.14159265358979323846 * 8000.0 * time);
        audio.samples[frame * 2u] = static_cast<float>(sample);
        audio.samples[frame * 2u + 1u] = static_cast<float>(sample);
    }
    return audio;
}

bool contains(const std::vector<std::string>& values, const std::string& expected) {
    return std::find(values.begin(), values.end(), expected) != values.end();
}

void testCatalogOnlyUsesExistingProcessors() {
    const auto& catalog = ventu::soundCompletionPluginCatalog();
    require(catalog.size() == 8u, "the curated completion catalogue should expose eight entries");

    std::size_t quantumCount = 0u;
    std::size_t masteringCount = 0u;
    for (const auto& plugin : catalog) {
        if (plugin.kind == ventu::SoundCompletionPluginKind::QuantumDsp) {
            ++quantumCount;
            require(ventu::findQuantumAudioPlugin(plugin.id) != nullptr,
                    "each DSP entry must resolve to an existing Quantum Audio processor");
        } else if (plugin.kind == ventu::SoundCompletionPluginKind::Mastering) {
            ++masteringCount;
        }
    }
    require(quantumCount == 7u, "seven curated entries should be existing Quantum DSP modules");
    require(masteringCount == 1u, "the final safety entry should use the existing mastering engine");
}

void testAnalysisAndPlanAreDeterministic() {
    const auto audio = lowEndSideFixture();
    const auto analysis = ventu::analyzeSoundForCompletion(audio);
    require(analysis.valid, "valid stereo audio should be analyzed");
    require(analysis.truePeakMeasured, "analysis should include an offline true-peak measurement");
    require(analysis.bands.valid, "analysis should include finite band metrics");
    require(analysis.bands.lowSideToMidRatio > 0.12,
            "fixture should expose excessive low-frequency side energy");

    const auto profile = ventu::makeSoundCompletionProfile(ventu::SoundTarget::HeavyweightHipHop);
    const auto first = ventu::buildSoundCompletionPlan(audio, profile);
    const auto second = ventu::buildSoundCompletionPlan(audio, profile);
    require(first.valid && second.valid, "the completion planner should accept a valid profile");
    require(first.plugins.size() == second.plugins.size(),
            "identical inputs should yield identical plugin counts");
    require(first.sourceFingerprint == second.sourceFingerprint,
            "identical buffers should yield identical source fingerprints");
    for (std::size_t index = 0u; index < first.plugins.size(); ++index) {
        require(first.plugins[index].pluginId == second.plugins[index].pluginId,
                "identical inputs should preserve plugin order");
        require(first.plugins[index].parameters.amount == second.plugins[index].parameters.amount
                && first.plugins[index].parameters.tone == second.plugins[index].parameters.tone
                && first.plugins[index].parameters.rate == second.plugins[index].parameters.rate
                && first.plugins[index].parameters.mix == second.plugins[index].parameters.mix,
                "identical inputs should preserve plugin parameters");
    }
    require(contains([&]() {
        std::vector<std::string> ids;
        for (const auto& step : first.plugins) ids.push_back(step.pluginId);
        return ids;
    }(), "quark-confiner"), "low-end side imbalance should select QUARK-CONFINER");
    require(contains([&]() {
        std::vector<std::string> ids;
        for (const auto& step : first.plugins) ids.push_back(step.pluginId);
        return ids;
    }(), "charm-exciter"),
            "a simultaneous upper-band deficit should also select CHARM-EXCITER");
    require(first.masteringRequired, "a non-empty completion chain should include final safety mastering");
}

void testAutomaticCompletionAppliesAndReports() {
    auto audio = lowEndSideFixture();
    const auto original = audio.samples;
    const auto result = ventu::autoCompleteSound(
        audio, ventu::makeSoundCompletionProfile(ventu::SoundTarget::HeavyweightHipHop));

    require(result.success, "automatic completion should succeed on valid offline audio");
    require(result.changed, "a selected DSP chain should commit changed samples");
    require(!result.appliedPluginIds.empty(), "the report should list applied plugin IDs");
    require(contains(result.appliedPluginIds, "quark-confiner"),
            "the report should identify the low-end centering processor");
    require(audio.samples != original, "successful completion should commit the processed samples");
    require(result.after.valid, "the committed output should be analyzed again");
    require(result.masteringApplied, "the completion path should run its final mastering stage");
    require(result.after.truePeakDbtp <= -0.90,
            "the final linked limiter should enforce the default -1 dBTP ceiling");
}

void testWideProfileSelectsStereoProcessorOnlyWhenSafe() {
    const auto audio = correlatedStereoFixture();
    auto profile = ventu::makeSoundCompletionProfile(ventu::SoundTarget::Wide);
    const auto plan = ventu::buildSoundCompletionPlan(audio, profile);
    require(plan.valid, "the Wide profile should accept valid stereo audio");
    require(contains([&]() {
        std::vector<std::string> ids;
        for (const auto& step : plan.plugins) ids.push_back(step.pluginId);
        return ids;
    }(), "string-tension"), "the Wide profile should propose its curated stereo processor");

    auto mono = audio;
    mono.channels = 1;
    mono.samples.resize(mono.samples.size() / 2u);
    const auto monoPlan = ventu::buildSoundCompletionPlan(mono, profile);
    require(monoPlan.valid, "the Wide profile should support mono source material");
    require(!contains([&]() {
        std::vector<std::string> ids;
        for (const auto& step : monoPlan.plugins) ids.push_back(step.pluginId);
        return ids;
    }(), "string-tension"), "mono input must never receive a stereo widening plugin");
}

void testSilentAudioRemainsUntouched() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.assign(48000u * 2u, 0.0F);
    const auto original = audio.samples;

    const auto result = ventu::autoCompleteSound(audio);
    require(result.success, "silent but structurally valid audio should be accepted");
    require(!result.changed, "the planner should not insert effects into silent material");
    require(audio.samples == original, "a no-op completion must preserve the original signal");
    require(result.appliedPluginIds.empty(), "a no-op completion should have an empty DSP chain");
}

void testStalePlanAndModifiedProposalAreRejected() {
    auto audio = lowEndSideFixture();
    auto plan = ventu::buildSoundCompletionPlan(audio);
    require(plan.valid && !plan.plugins.empty(), "fixture should produce a non-empty plan");

    audio.samples[0] += 0.001F;
    const auto changedSource = audio.samples;
    const auto stale = ventu::applySoundCompletion(plan, audio);
    require(!stale.success, "a plan bound to older source samples must be rejected");
    require(audio.samples == changedSource, "stale-plan rejection must not mutate source samples");

    auto freshAudio = lowEndSideFixture();
    auto modifiedPlan = ventu::buildSoundCompletionPlan(freshAudio);
    require(modifiedPlan.valid && !modifiedPlan.plugins.empty(),
            "fixture should produce a proposal for tamper testing");
    modifiedPlan.plugins.front().pluginId = "untrusted-plugin";
    const auto original = freshAudio.samples;
    const auto rejected = ventu::applySoundCompletion(modifiedPlan, freshAudio);
    require(!rejected.success, "a manually modified processor list must be rejected");
    require(freshAudio.samples == original,
            "a modified proposal must not reach the DSP chain");
}

void testInvalidInputAndProfileAreRejected() {
    auto invalidAudio = lowEndSideFixture();
    invalidAudio.samples[17] = std::numeric_limits<float>::quiet_NaN();
    const auto original = invalidAudio.samples;
    const auto invalidAnalysis = ventu::analyzeSoundForCompletion(invalidAudio);
    require(!invalidAnalysis.valid, "non-finite source samples must be rejected");
    const auto invalidResult = ventu::autoCompleteSound(invalidAudio);
    require(!invalidResult.success, "automatic completion must reject invalid source samples");
    require(std::isnan(invalidAudio.samples[17]) && invalidAudio.samples.size() == original.size(),
            "invalid source samples must remain untouched");

    const auto audio = lowEndSideFixture();
    auto invalidProfile = ventu::makeSoundCompletionProfile(ventu::SoundTarget::HeavyweightHipHop);
    invalidProfile.maximumPluginStages = 8u;
    require(!ventu::buildSoundCompletionPlan(audio, invalidProfile).valid,
            "profile stage limits above the curated bound must be rejected");
    invalidProfile = ventu::makeSoundCompletionProfile(ventu::SoundTarget::HeavyweightHipHop);
    invalidProfile.target = static_cast<ventu::SoundTarget>(99);
    require(!ventu::buildSoundCompletionPlan(audio, invalidProfile).valid,
            "unknown target values must be rejected");
}

} // namespace

int main() {
    testCatalogOnlyUsesExistingProcessors();
    testAnalysisAndPlanAreDeterministic();
    testAutomaticCompletionAppliesAndReports();
    testWideProfileSelectsStereoProcessorOnlyWhenSafe();
    testSilentAudioRemainsUntouched();
    testStalePlanAndModifiedProposalAreRejected();
    testInvalidInputAndProfileAreRejected();
    std::cout << "VentuSample sound completion tests passed.\n";
    return 0;
}
