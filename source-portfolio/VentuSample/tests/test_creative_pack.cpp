#include "creative_pack.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream),
                       std::istreambuf_iterator<char>());
}

ventu::AudioBuffer makeReference() {
    ventu::Parameters parameters;
    parameters.sampleRate = 44100;
    parameters.lowPassHz = 18000;
    parameters.bpm = 120;
    parameters.bars = 2;
    parameters.variations = 1;
    parameters.seed = 42017;
    parameters.style = ventu::Style::EastCoast;
    return ventu::render(parameters, 0);
}

void testReferenceAnalysis() {
    const auto reference = makeReference();
    ventu::ReferenceAnalysis analysis;
    std::string error;
    require(ventu::analyzeReference(reference, analysis, error),
            "reference analyser should accept a valid stereo render");
    require(error.empty(), "successful reference analysis should not return an error");
    require(analysis.sampleRate == reference.sampleRate &&
            analysis.analyzedFrames == reference.frames(),
            "reference report should preserve input sample identity");
    require(analysis.estimatedBpm >= 60 && analysis.estimatedBpm <= 190,
            "estimated BPM must stay within the supported musical range");
    require(analysis.recommendedDensityPercent >= 18 &&
            analysis.recommendedDensityPercent <= 92,
            "reference density recommendation must be bounded");

    ventu::Parameters adapted;
    ventu::applyReference(analysis, adapted);
    require(adapted.bpm >= 60 && adapted.bpm <= 190,
            "reference adaptation must preserve valid tempo settings");
}

void testReferenceKeyEstimation() {
    ventu::AudioBuffer chord;
    chord.sampleRate = 48000;
    chord.channels = 2;
    constexpr std::size_t frames = 48000u * 4u;
    constexpr double pi = 3.14159265358979323846;
    const std::array<double, 3> frequencies{261.625565, 329.627557, 391.995436};
    chord.samples.resize(frames * 2u);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / chord.sampleRate;
        double sample = 0.0;
        for (const double frequency : frequencies)
            sample += 0.20 * std::sin(2.0 * pi * frequency * time);
        chord.samples[frame * 2u] = static_cast<float>(sample);
        chord.samples[frame * 2u + 1u] = static_cast<float>(sample);
    }

    ventu::ReferenceAnalysis analysis;
    std::string error;
    require(ventu::analyzeReference(chord, analysis, error),
            "C-major reference chord should be accepted");
    require(analysis.rootNote == 0 && analysis.scale == ventu::Scale::Major,
            "chroma analysis should map a C-major triad to C major");
}

void testCompleteApplicationPack() {
    const auto root = std::filesystem::temp_directory_path() /
        "ventusample-creative-pack-tests";
    std::error_code cleanupError;
    std::filesystem::remove_all(root, cleanupError);
    std::filesystem::create_directories(root, cleanupError);
    require(!cleanupError, "creative pack test root should be created");

    const auto reference = makeReference();
    const auto referencePath = root / "reference.wav";
    std::string error;
    require(ventu::writeWave(referencePath, reference, error),
            "reference WAV fixture should be written");

    ventu::CreativePackSettings settings;
    settings.packName = "Test Application Sounds";
    settings.domain = ventu::CineForgeDomain::Application;
    settings.mode = ventu::CreativePackMode::Reference;
    settings.music.sampleRate = 44100;
    settings.music.lowPassHz = 18000;
    settings.musicVariations = 1;
    settings.music.bars = 1;
    settings.seed = 774411u;
    settings.referencePath = referencePath;
    settings.outputDirectory = root;
    settings.includeMusic = true;
    settings.includeStems = true;
    settings.includeMidi = true;
    settings.includeOneShots = true;
    settings.includeCineForge = true;

    ventu::CreativePackResult result;
    require(ventu::generateCreativePack(settings, result),
            "reference-driven complete application pack should generate");
    require(result.success && result.referenceAnalyzed,
            "successful reference pack should include its analysis receipt");
    require(std::filesystem::exists(result.manifestPath),
            "creative pack manifest should exist");
    require(result.files.size() >= 70u,
            "complete pack should include music, stems, one-shots and CineForge layers");

    bool foundMusic = false;
    bool foundDrums = false;
    bool foundMidi = false;
    bool foundAppSound = false;
    for (const auto& path : result.files) {
        const auto name = path.filename().string();
        foundMusic = foundMusic || name.find("Music_01.wav") != std::string::npos;
        foundDrums = foundDrums || name.find("Drums_01.wav") != std::string::npos;
        foundMidi = foundMidi || path.extension() == ".mid";
        foundAppSound = foundAppSound || name.find("ButtonClick") != std::string::npos;
    }
    require(foundMusic && foundDrums && foundMidi && foundAppSound,
            "application pack should include music, stems, MIDI and application UI SFX");
    const auto manifest = readFile(result.manifestPath);
    require(manifest.find("ventu.creative-pack.v1") != std::string::npos &&
            manifest.find("application") != std::string::npos &&
            manifest.find("reference_analysis") != std::string::npos,
            "manifest should record domain and reference provenance");

    ventu::CreativePackResult collision;
    require(!ventu::generateCreativePack(settings, collision),
            "existing pack folders must never be overwritten");
    std::filesystem::remove_all(root, cleanupError);
}

void testOperatingSystemSoundBank() {
    const auto root = std::filesystem::temp_directory_path() /
        "ventusample-os-soundbank-tests";
    std::error_code cleanupError;
    std::filesystem::remove_all(root, cleanupError);
    std::filesystem::create_directories(root, cleanupError);
    require(!cleanupError, "OS soundbank root should be created");

    ventu::CreativePackSettings settings;
    settings.packName = "Operating System Cues";
    settings.domain = ventu::CineForgeDomain::OperatingSystem;
    settings.mode = ventu::CreativePackMode::Parameters;
    settings.musicVariations = 1;
    settings.music.sampleRate = 48000;
    settings.outputDirectory = root;
    settings.includeMusic = false;
    settings.includeStems = false;
    settings.includeMidi = false;
    settings.includeOneShots = false;
    settings.includeCineForge = true;

    ventu::CreativePackResult result;
    require(ventu::generateCreativePack(settings, result),
            "operating-system SFX package should generate");
    bool foundStartup = false;
    bool foundDeviceConnect = false;
    for (const auto& path : result.files) {
        const auto name = path.filename().string();
        foundStartup = foundStartup || name.find("SystemStartup") != std::string::npos;
        foundDeviceConnect = foundDeviceConnect ||
            name.find("DeviceConnect") != std::string::npos;
    }
    require(foundStartup && foundDeviceConnect,
            "OS palette should contain startup and device lifecycle sounds");
    std::filesystem::remove_all(root, cleanupError);
}

void testSeededRandomMode() {
    const auto root = std::filesystem::temp_directory_path() /
        "ventusample-random-pack-tests";
    std::error_code cleanupError;
    std::filesystem::remove_all(root, cleanupError);
    std::filesystem::create_directories(root / "first", cleanupError);
    std::filesystem::create_directories(root / "second", cleanupError);
    require(!cleanupError, "random pack roots should be created");

    ventu::CreativePackSettings settings;
    settings.packName = "Seeded Random";
    settings.mode = ventu::CreativePackMode::Random;
    settings.seed = 8675309u;
    settings.musicVariations = 1;
    settings.music.sampleRate = 22050;
    settings.music.lowPassHz = 10000;
    settings.includeStems = false;
    settings.includeMidi = false;
    settings.includeOneShots = false;
    settings.includeCineForge = false;
    settings.outputDirectory = root / "first";

    ventu::CreativePackResult first;
    require(ventu::generateCreativePack(settings, first),
            "seeded random mode should generate with bounded random parameters");
    settings.outputDirectory = root / "second";
    ventu::CreativePackResult second;
    require(ventu::generateCreativePack(settings, second),
            "the same random seed should be reusable in a separate output directory");
    require(first.seed == second.seed && !first.files.empty() && !second.files.empty(),
            "seeded random packs should retain their selected seed");
    require(readFile(first.files.front()) == readFile(second.files.front()),
            "identical random seeds should produce byte-identical music renders");
    std::filesystem::remove_all(root, cleanupError);
}

} // namespace

int main() {
    testReferenceAnalysis();
    testReferenceKeyEstimation();
    testCompleteApplicationPack();
    testOperatingSystemSoundBank();
    testSeededRandomMode();
    std::cout << "VentuSample creative reference pack tests passed.\n";
    return 0;
}
