#include "living_audio_enhancer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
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

ventu::AudioBuffer makeTone(int sampleRate, int channels, std::size_t frames) {
    ventu::AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = channels;
    audio.samples.resize(frames * static_cast<std::size_t>(channels));
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float value = static_cast<float>(0.72 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0
            * static_cast<double>(frame) / static_cast<double>(sampleRate)));
        for (int channel = 0; channel < channels; ++channel)
            audio.samples[frame * static_cast<std::size_t>(channels)
                          + static_cast<std::size_t>(channel)] = value;
    }
    return audio;
}

void testBypassIsBitExact() {
    auto audio = makeTone(48000, 2, 2048u);
    const auto original = audio.samples;
    ventu::LivingAudioOptions options;
    const auto report = ventu::enhanceAudio(audio, options);
    require(report.valid && !report.processed, "disabled enhancer should report a valid bypass");
    require(audio.samples == original, "disabled enhancer must preserve every input sample");
    require(report.frames == 2048u, "bypass should preserve frame count");
}

void testSeededOfflineProcessingIsRepeatable() {
    auto first = makeTone(48000, 2, 8192u);
    auto second = first;
    ventu::LivingAudioOptions options;
    options.enabled = true;
    options.seed = 0x12345678u;
    const auto a = ventu::enhanceAudio(first, options);
    const auto b = ventu::enhanceAudio(second, options);
    require(a.valid && b.valid && a.processed && b.processed,
            "enabled enhancer should process valid stereo audio");
    require(first.samples == second.samples,
            "the same audio, options and seed must render identical samples");
    require(first.frames() == 8192u, "offline enhancement must preserve frame count");
    require(a.latencyFrames > 0u, "oversampling and lookahead latency should be reported");
}

void testLinkedStereoAndCeiling() {
    auto audio = makeTone(48000, 2, 12000u);
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        const float impulse = frame == 4000u ? 1.8F : 0.0F;
        audio.samples[frame * 2u] += impulse;
        audio.samples[frame * 2u + 1u] += impulse;
    }
    ventu::LivingAudioOptions options;
    options.enabled = true;
    options.noiseAmount = 0.0F;
    options.warmth = 0.0F;
    options.outputCeiling = 0.90F;
    const auto report = ventu::enhanceAudio(audio, options);
    require(report.valid && report.processed, "limiter test audio should process");
    require(report.outputSamplePeak <= 0.9001, "lookahead stage must enforce its linked sample ceiling");
    for (std::size_t frame = 0; frame < audio.frames(); ++frame)
        require(audio.samples[frame * 2u] == audio.samples[frame * 2u + 1u],
                "identical stereo channels must remain sample-identical");
}

void testMonoAndBlockStreaming() {
    auto mono = makeTone(44100, 1, 5000u);
    ventu::LivingAudioOptions options;
    options.enabled = true;
    options.seed = 77u;

    ventu::LivingAudioEnhancer whole;
    ventu::LivingAudioEnhancer split;
    require(whole.prepare(44100, 1) && split.prepare(44100, 1),
            "mono processors should prepare");
    whole.reset(options.seed);
    split.reset(options.seed);

    std::vector<float> wholeOutput(mono.samples.size(), 0.0F);
    std::vector<float> splitOutput(mono.samples.size(), 0.0F);
    require(whole.processBlock(mono.samples.data(), wholeOutput.data(),
                               mono.frames(), options),
            "single-block processing should succeed");
    require(split.processBlock(mono.samples.data(), splitOutput.data(), 1733u, options),
            "first split block should succeed");
    const std::size_t offset = 1733u;
    require(split.processBlock(mono.samples.data() + offset,
                               splitOutput.data() + offset,
                               mono.frames() - offset, options),
            "second split block should succeed");
    require(wholeOutput == splitOutput,
            "streaming output must not depend on host block partitioning");
}

void testInvalidInputDoesNotMutate() {
    auto audio = makeTone(48000, 2, 128u);
    audio.samples[17] = std::numeric_limits<float>::quiet_NaN();
    const auto original = audio.samples;
    ventu::LivingAudioOptions options;
    options.enabled = true;
    const auto report = ventu::enhanceAudio(audio, options);
    require(!report.valid, "non-finite input must be rejected");
    require(audio.samples.size() == original.size() && std::isnan(audio.samples[17]),
            "failed processing must leave the original buffer untouched");
}

void testPackExportUsesTheEnhancer() {
    ventu::Parameters parameters;
    parameters.target = ventu::Target::Drums;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.livingEnhancementEnabled = true;
    parameters.livingWarmthPercent = 54;
    parameters.livingTransientPunchPercent = 31;
    parameters.livingStereoWidthPercent = 48;
    parameters.livingDeHarshPercent = 37;

    const auto output = std::filesystem::temp_directory_path() / "ventusample-living-enhancer-pack";
    std::error_code error;
    std::filesystem::remove_all(output, error);
    const auto result = ventu::generatePack(parameters, output);
    require(static_cast<bool>(result), "enabled Living Audio Enhancer should export a pack");
    require(result.files.size() == 1u, "drum target should export one enhanced file");

    std::ifstream manifestFile(output / "ventusample_manifest.json", std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(manifestFile)),
                               std::istreambuf_iterator<char>());
    require(manifest.find("living-audio-enhancer-4x-v1") != std::string::npos,
            "pack manifest should identify the enhancement algorithm");
    require(manifest.find("\"warmth_percent\": 54") != std::string::npos,
            "pack manifest should include the exact enhancement controls");
    require(manifest.find("\"audio_enhancement\":") != std::string::npos,
            "each variation should record its dedicated deterministic seed");

    std::filesystem::remove_all(output, error);
}

void testInvalidPrepareAndOptions() {
    ventu::LivingAudioEnhancer processor;
    require(!processor.prepare(48000, 8), "more than two channels must be rejected");
    require(processor.prepare(96000, 2, 2.0, 80.0, 4u),
            "valid stereo 4x configuration should prepare");
    ventu::LivingAudioOptions options;
    options.enabled = true;
    options.warmth = 1.5F;
    float input[2]{0.1F, -0.1F};
    float output[2]{0.0F, 0.0F};
    require(!processor.processBlock(input, output, 1u, options),
            "out-of-range controls must be rejected before state or output mutation");
    require(output[0] == 0.0F && output[1] == 0.0F,
            "rejected controls must not touch output");
}

} // namespace

int main() {
    testBypassIsBitExact();
    testSeededOfflineProcessingIsRepeatable();
    testLinkedStereoAndCeiling();
    testMonoAndBlockStreaming();
    testInvalidInputDoesNotMutate();
    testInvalidPrepareAndOptions();
    testPackExportUsesTheEnhancer();
    std::cout << "VentuSample living audio enhancer tests passed.\n";
    return 0;
}
