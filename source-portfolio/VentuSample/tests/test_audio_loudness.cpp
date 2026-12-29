#include "audio_loudness.hpp"
#include "analysis/signal_analysis_v1.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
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

ventu::AudioBuffer tone(int sampleRate, int channels, double peak, double seconds) {
    ventu::AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = channels;
    const auto frames = static_cast<std::size_t>(
        std::llround(static_cast<double>(sampleRate) * seconds)
    );
    audio.samples.resize(frames * static_cast<std::size_t>(channels));
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const float sample = static_cast<float>(
            peak * std::sin(2.0 * 3.14159265358979323846 * 997.0 * time)
        );
        for (int channel = 0; channel < channels; ++channel)
            audio.samples[frame * static_cast<std::size_t>(channels)
                          + static_cast<std::size_t>(channel)] = sample;
    }
    return audio;
}

void testStereoCalibrationAcrossSampleRates() {
    constexpr double peak = 0.12589254117941673;
    for (const int sampleRate : std::array<int, 4>{22050, 44100, 48000, 96000}) {
        const auto report = ventu::analyzeIntegratedLoudness(tone(sampleRate, 2, peak, 2.0));
        require(report.valid && report.integratedLufs.has_value(),
                "a valid stereo tone must produce integrated loudness");
        require(std::abs(*report.integratedLufs - (-18.0)) < 0.04,
                "a dual-channel -18 dBFS 997 Hz sine must measure near -18 LUFS");
        require(report.blockCount > 1u &&
                report.absoluteGatedBlockCount == report.blockCount &&
                report.relativeGatedBlockCount == report.blockCount,
                "steady-state tone blocks must remain above both gates");
    }
}

void testMonoCalibration() {
    constexpr double peak = 0.12589254117941673;
    const auto report = ventu::analyzeIntegratedLoudness(tone(48000, 1, peak, 2.0));
    require(report.valid && report.integratedLufs.has_value(),
            "a valid mono tone must produce integrated loudness");
    require(std::abs(*report.integratedLufs - (-21.01)) < 0.04,
            "a mono -18 dBFS peak sine must measure near -21.01 LUFS");
}

void testRelativeGateAndReadOnlyBehavior() {
    auto audio = tone(48000, 2, 0.5, 4.0);
    for (std::size_t frame = 2u * 48000u; frame < audio.frames(); ++frame) {
        for (std::size_t channel = 0; channel < 2u; ++channel)
            audio.samples[frame * 2u + channel] *= 0.01F;
    }
    const auto original = audio.samples;
    const auto report = ventu::analyzeIntegratedLoudness(audio);
    require(report.valid && report.integratedLufs.has_value(),
            "a mixed-level stereo signal must be measured");
    require(report.absoluteGatedBlockCount > report.relativeGatedBlockCount,
            "the relative gate must remove quieter blocks that pass the absolute gate");
    require(audio.samples == original, "loudness analysis must not modify the source buffer");
}

void testShortSilenceAndInvalidInput() {
    const auto shortReport = ventu::analyzeIntegratedLoudness(tone(48000, 2, 0.5, 0.25));
    require(shortReport.valid && !shortReport.integratedLufs.has_value(),
            "audio shorter than 400 ms must report no integrated value");
    require(shortReport.blockCount == 0u, "short audio must not fabricate a partial gating block");

    ventu::AudioBuffer silence;
    silence.sampleRate = 48000;
    silence.channels = 2;
    silence.samples.assign(48000u, 0.0F);
    const auto silentReport = ventu::analyzeIntegratedLoudness(silence);
    require(silentReport.valid && !silentReport.integratedLufs.has_value(),
            "silence below the absolute gate must not produce an LUFS number");
    require(silentReport.absoluteGatedBlockCount == 0u,
            "silent audio must be excluded by the absolute gate");

    auto malformed = tone(48000, 2, 0.2, 0.5);
    malformed.channels = 3;
    require(!ventu::analyzeIntegratedLoudness(malformed).valid,
            "unknown channel layouts must be rejected");

    auto contaminated = tone(48000, 1, 0.2, 0.5);
    contaminated.samples[12] = std::numeric_limits<float>::quiet_NaN();
    require(!ventu::analyzeIntegratedLoudness(contaminated).valid,
            "non-finite input samples must be rejected");
}

void testVersionedCLoudnessBridge() {
    auto audio = tone(48000, 2, 0.12589254117941673, 2.0);
    ventusample_audio_buffer_view_v1 view{};
    view.samples = audio.samples.data();
    view.frames = static_cast<uint64_t>(audio.frames());
    view.sample_rate = static_cast<uint32_t>(audio.sampleRate);
    view.channels = static_cast<uint32_t>(audio.channels);

    ventusample_audio_loudness_v1 report{};
    report.struct_size = VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE;
    report.abi_version = VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION;
    require(ventusample_audio_loudness_analyze_v1(&view, &report) ==
                VENTUSAMPLE_AUDIO_LOUDNESS_OK,
            "the versioned C ABI must analyze a valid 48 kHz buffer");
    require(report.integrated_valid == 1u &&
            std::abs(report.integrated_lufs - (-18.0)) < 0.04,
            "the C ABI must preserve integrated loudness calibration");
    require(report.momentary_valid == 0u && report.short_term_valid == 0u &&
            report.momentary_lufs == 0.0 && report.short_term_lufs == 0.0,
            "unsupported momentary and short-term values must remain explicitly invalid");

    char json[512]{};
    uint64_t written = 0u;
    require(ventusample_audio_loudness_json_v1(&report, json, sizeof(json), &written) ==
                VENTUSAMPLE_AUDIO_LOUDNESS_OK,
            "the C ABI must serialize a validated loudness report");
    require(written > 0u && std::string(json).find("\"integrated_lufs_milli\":-18000") != std::string::npos,
            "the JSON ABI must encode milli-LUFS as a locale-independent integer");

    auto shortAudio = tone(48000, 2, 0.5, 0.25);
    view.samples = shortAudio.samples.data();
    view.frames = static_cast<uint64_t>(shortAudio.frames());
    ventusample_audio_loudness_v1 shortReport{};
    shortReport.struct_size = VENTUSAMPLE_AUDIO_LOUDNESS_V1_SIZE;
    shortReport.abi_version = VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION;
    require(ventusample_audio_loudness_analyze_v1(&view, &shortReport) ==
                VENTUSAMPLE_AUDIO_LOUDNESS_OK && shortReport.integrated_valid == 0u,
            "short but structurally valid audio must return an invalid window, not a fabricated value");
}

void testPackManifestContainsLoudness() {
    ventu::Parameters parameters;
    parameters.target = ventu::Target::Drums;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 93;
    parameters.bars = 1;
    parameters.variations = 1;
    const auto output = std::filesystem::temp_directory_path() / "ventusample-loudness-pack-test";
    std::error_code error;
    std::filesystem::remove_all(output, error);

    const auto result = ventu::generatePack(parameters, output);
    require(static_cast<bool>(result), "a sample pack with loudness metadata must export");
    std::ifstream stream(output / "ventusample_manifest.json", std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(stream)),
                               std::istreambuf_iterator<char>());
    require(stream.good() || stream.eof(), "the generated manifest must be readable");
    require(manifest.find("\"loudness_standard\": \"ITU-R BS.1770-5\"") != std::string::npos,
            "the pack must declare the loudness measurement standard");
    require(manifest.find("\"integrated_lufs\": null") == std::string::npos,
            "a multi-second generated loop must contain a numeric LUFS result");
    std::filesystem::remove_all(output, error);
}
}

int main() {
    testStereoCalibrationAcrossSampleRates();
    testMonoCalibration();
    testRelativeGateAndReadOnlyBehavior();
    testShortSilenceAndInvalidInput();
    testPackManifestContainsLoudness();
    testVersionedCLoudnessBridge();
    std::cout << "VentuSample integrated loudness tests passed.\n";
    return 0;
}
