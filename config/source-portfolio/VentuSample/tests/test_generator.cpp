#include "generator.hpp"

#include <array>
#include <atomic>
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

void testValidation() {
    ventu::Parameters p;
    require(ventu::validate(p).empty(), "default parameters should validate");
    p.bpm = 40;
    require(!ventu::validate(p).empty(), "out-of-range BPM should be rejected");
    p.bpm = 93;
    p.sourceChopSteps = 12;
    require(!ventu::validate(p).empty(), "unsupported source chop grid should be rejected");
    p.sourceChopSteps = 4;
    p.lowPassHz = 20;
    require(!ventu::validate(p).empty(), "invalid filter ordering should be rejected");
    p.lowPassHz = 18000;
    p.sampleRate = 22050;
    require(!ventu::validate(p).empty(), "low-pass above the Nyquist limit should be rejected");
    require(ventu::render(p, 0).samples.empty(), "invalid parameters should not allocate an audio render");
    p.sampleRate = 96000; p.lowPassHz = 18000; p.bpm = 60; p.bars = 16; p.variations = 32;
    require(!ventu::validate(p).empty(), "oversized pack estimate should be rejected");
}

void testLivingInstrumentForgeFeedsTheMainRenderer() {
    ventu::Parameters p;
    p.target = ventu::Target::Melody;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.bpm = 120;
    p.bars = 1;
    p.variations = 1;
    p.microHumanize = false;
    p.seed = 2468;

    p.timbre = ventu::Timbre::Pluck;
    const auto pluckA = ventu::render(p, 0);
    const auto pluckB = ventu::render(p, 0);
    require(!pluckA.samples.empty(), "living instrument forge should feed melody rendering");
    require(pluckA.samples == pluckB.samples, "instrument rendering must remain deterministic");

    p.timbre = ventu::Timbre::Strings;
    const auto strings = ventu::render(p, 0);
    require(!strings.samples.empty() && strings.samples != pluckA.samples,
            "different instrument models should change the rendered melody");
    require(ventu::measure(strings).rms > 0.0, "living string render must not be silent");
}

void testDeterministicRender() {
    ventu::Parameters p;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.bpm = 120;
    p.bars = 1;
    p.variations = 2;
    const auto first = ventu::render(p, 0);
    const auto second = ventu::render(p, 0);
    const auto alternate = ventu::render(p, 1);
    require(first.samples.size() == second.samples.size(), "same seed should preserve frame count");
    require(first.samples == second.samples, "same seed should render identical samples");
    require(first.samples != alternate.samples, "different variation should alter rendered samples");
    require(first.frames() == static_cast<std::size_t>(22050 * 2), "one bar at 120 BPM should be two seconds");
    const auto stats = ventu::measure(first);
    require(std::isfinite(stats.peak) && stats.peak <= 0.967, "master peak should remain at or below -0.3 dBFS");
    require(std::isfinite(stats.rms) && stats.rms > 0.0, "rendered audio should have a finite non-zero RMS");
}

void testSeedDomainsAreStableAndIndependent() {
    constexpr std::uint32_t master = 0x12345678u;
    const auto pattern = ventu::deriveSeed(master, 3, ventu::SeedDomain::Pattern);
    require(pattern == ventu::deriveSeed(master, 3, ventu::SeedDomain::Pattern),
            "the same master seed, variation and domain must derive the same stream seed");

    const std::array domains{
        ventu::SeedDomain::Pattern,
        ventu::SeedDomain::Pitch,
        ventu::SeedDomain::Envelope,
        ventu::SeedDomain::Noise,
        ventu::SeedDomain::Modulation,
        ventu::SeedDomain::Jitter,
    };
    std::array<std::uint32_t, 6> seeds{};
    for (std::size_t index = 0; index < domains.size(); ++index) {
        seeds[index] = ventu::deriveSeed(master, 3, domains[index]);
        for (std::size_t previous = 0; previous < index; ++previous) {
            require(seeds[index] != seeds[previous],
                    "different random domains must derive distinct stream seeds");
        }
    }

    require(pattern != ventu::deriveSeed(master, 4, ventu::SeedDomain::Pattern),
            "a different variation must derive a different stream seed");
    require(ventu::deriveSeed(0xFFFFFFFFu, -1, ventu::SeedDomain::Noise)
                == ventu::deriveSeed(0xFFFFFFFFu, -1, ventu::SeedDomain::Noise),
            "negative variation values must remain deterministic without signed overflow");
}

void testPhraseGridAndSwing() {
    ventu::Parameters p;
    p.style = ventu::Style::HarlemDipTrap;
    p.target = ventu::Target::FullLoop;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.bpm = 93;
    p.bars = 4;
    p.variations = 2;
    p.swingPercent = 62;
    p.densityPercent = 85;
    p.microHumanize = false;

    const auto swung = ventu::render(p, 0);
    const auto repeated = ventu::render(p, 0);
    require(!swung.samples.empty(), "four-bar phrase should render audio");
    require(swung.samples == repeated.samples, "phrase cadence and swing must remain seed-deterministic");

    const auto expectedFrames = static_cast<std::size_t>(
        std::ceil((60.0 / p.bpm) * 4.0 * p.bars * p.sampleRate));
    require(swung.frames() == expectedFrames, "phrase grid must preserve exact bar duration");

    p.swingPercent = 50;
    const auto straight = ventu::render(p, 0);
    require(swung.samples != straight.samples, "swing must move offbeat drum and melodic events");

    const auto stats = ventu::measure(swung);
    require(std::isfinite(stats.peak) && stats.peak <= 0.967,
            "phrase rendering must retain the master sample-peak ceiling");
}


void testInterSamplePeakEstimate() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 128u;
    constexpr double pi = 3.14159265358979323846;
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double phase = 2.0 * pi * 0.25 * static_cast<double>(frame) + pi / 4.0;
        const float sample = static_cast<float>(0.8 * std::sin(phase));
        audio.samples.push_back(sample);
        audio.samples.push_back(sample);
    }

    const auto stats = ventu::measure(audio);
    require(stats.interSamplePeakEstimate >= stats.peak,
            "inter-sample estimate must never understate the measured sample peak");
    require(stats.interSamplePeakEstimate > stats.peak * 1.2,
            "four-times interpolation should reveal peaks between stored samples");
    require(stats.interSamplePeakEstimate < 0.85,
            "windowed-sinc interpolation should preserve the signal amplitude");
}

void testCadenceGridAudit() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.assign(48000u * 2u, 0.0F);
    // At 120 BPM the sixteenth-note grid is 6,000 frames; step 2 is swung
    // by 32% of one beat at 58% swing.
    audio.eventFrames = {0u, 13920u, 18000u};
    const auto aligned = ventu::analyzeCadence(audio, 120, 58);
    require(aligned.valid && aligned.analyzed, "valid scheduled events should be analyzed");
    require(aligned.eventCount == 3u && aligned.onGridCount == 3u,
            "straight and swung events should match their shared grid");
    require(aligned.offGridCount == 0u && aligned.gridAccuracyPercent == 100.0,
            "fully aligned events should score 100 percent");

    audio.eventFrames.push_back(19000u);
    const auto displaced = ventu::analyzeCadence(audio, 120, 58);
    require(displaced.valid && displaced.offGridCount == 1u,
            "an event outside tolerance should be reported off-grid");
    require(displaced.gridAccuracyPercent < 100.0 && displaced.maxDeviationMs > 0.0,
            "off-grid events should lower grid accuracy and expose deviation");

    audio.eventFrames = {audio.frames()};
    const auto outOfBounds = ventu::analyzeCadence(audio, 120, 58);
    require(!outOfBounds.valid, "events outside the audio buffer should be rejected");

    audio.eventFrames.clear();
    const auto empty = ventu::analyzeCadence(audio, 120, 58);
    require(empty.valid && !empty.analyzed, "one-shot or event-free audio should report cadence as not applicable");
}


void testStereoMetering() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {
        1.0F, 0.0F,
        0.0F, 1.0F,
       -1.0F, 0.0F,
        0.0F,-1.0F
    };
    const auto stats = ventu::measure(audio);
    require(std::abs(stats.leftRms - std::sqrt(0.5)) < 1.0e-6,
            "left-channel RMS should be measured independently");
    require(std::abs(stats.rightRms - std::sqrt(0.5)) < 1.0e-6,
            "right-channel RMS should be measured independently");
    require(std::abs(stats.stereoCorrelation) < 1.0e-6,
            "orthogonal stereo channels should have near-zero correlation");

    for (std::size_t frame = 0; frame < audio.frames(); ++frame)
        audio.samples[frame * 2u + 1u] = -audio.samples[frame * 2u];
    const auto antiPhase = ventu::measure(audio);
    require(std::abs(antiPhase.stereoCorrelation + 1.0) < 1.0e-6,
            "inverted right channel should report negative-one correlation");
}

void testTpdfDitherIsDeterministic() {
    const auto directory = std::filesystem::temp_directory_path() / "ventusample-dither-tests";
    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    std::filesystem::create_directories(directory, ec);
    require(!ec, "dither test directory should be created");

    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(4096u * 2u);
    for (std::size_t frame = 0; frame < 4096u; ++frame) {
        const float value = static_cast<float>(0.000025 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0 * static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    const auto readBytes = [](const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<char>(std::istreambuf_iterator<char>(stream),
                                 std::istreambuf_iterator<char>());
    };
    std::string error;
    ventu::WavExportOptions options;
    options.tpdfDither = true;
    options.ditherSeed = 0x1234u;
    require(ventu::writeWave(directory / "first.wav", audio, error, options),
            "dithered WAV should be written");
    require(ventu::writeWave(directory / "repeat.wav", audio, error, options),
            "repeat dithered WAV should be written");
    require(readBytes(directory / "first.wav") == readBytes(directory / "repeat.wav"),
            "fixed dither seed should produce byte-identical WAV output");

    options.ditherSeed = 0x5678u;
    require(ventu::writeWave(directory / "alternate.wav", audio, error, options),
            "alternate-seed dithered WAV should be written");
    require(readBytes(directory / "first.wav") != readBytes(directory / "alternate.wav"),
            "changing the dither seed should change low-level quantization noise");
    std::filesystem::remove_all(directory, ec);
}

void testPeakNormalizationIsOptInAndRecorded() {
    const auto directory = std::filesystem::temp_directory_path() / "ventusample-normalization-tests";
    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    std::filesystem::create_directories(directory, ec);
    require(!ec, "normalization test directory should be created");

    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {
        0.25F, -0.25F,
        0.125F, -0.125F,
       -0.25F, 0.25F,
       -0.125F, 0.125F
    };

    std::string error;
    ventu::WavExportMetadata untouchedMetadata;
    ventu::WavExportOptions options;
    require(ventu::writeWave(directory / "default.wav", audio, error, options, &untouchedMetadata),
            "default WAV export should succeed");
    require(!untouchedMetadata.normalized,
            "peak normalization must remain disabled by default");
    const auto untouched = ventu::loadWave(directory / "default.wav", error);
    require(error.empty(), "un-normalized WAV should be readable");
    require(std::abs(ventu::measure(untouched).peak - 0.25) < 2.0e-4,
            "opt-out export should preserve the source peak");

    options.normalizePeak = true;
    options.targetPeakDbfs = -6.0;
    ventu::WavExportMetadata normalizedMetadata;
    require(ventu::writeWave(directory / "normalized.wav", audio, error, options, &normalizedMetadata),
            "normalized WAV export should succeed");
    require(normalizedMetadata.normalized && !normalizedMetadata.normalizationSkipped,
            "WAV metadata should record applied peak normalization");
    const auto normalized = ventu::loadWave(directory / "normalized.wav", error);
    require(error.empty(), "normalized WAV should be readable");
    const double targetPeak = std::pow(10.0, -6.0 / 20.0);
    require(std::abs(ventu::measure(normalized).peak - targetPeak) < 2.0e-4,
            "normalization should reach the configured sample-peak target");
    std::filesystem::remove_all(directory, ec);
}

void testBillionaireGoldenEraProfile() {
    ventu::Parameters p;
    p.style = ventu::Style::BillionaireGoldenEra;
    p.target = ventu::Target::FullLoop;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.bpm = 93;
    p.bars = 4;
    p.variations = 1;
    p.microHumanize = false;

    require(ventu::toString(p.style) == "Billionaire Golden Era",
            "profile name must match the shared pack contract");
    require(ventu::validate(p).empty(), "Billionaire Golden Era parameters should validate");
    const auto first = ventu::render(p, 0);
    const auto repeated = ventu::render(p, 0);
    require(!first.samples.empty(), "Billionaire Golden Era should render a loop");
    require(first.samples == repeated.samples,
            "Billionaire Golden Era must remain deterministic for a fixed seed");

    p.style = ventu::Style::EastCoast;
    const auto eastCoast = ventu::render(p, 0);
    require(first.samples != eastCoast.samples,
            "Billionaire Golden Era should have distinct drum voicing");

    // Four distinct source regions make the fixed 0-2-1-3 crate order observable.
    ventu::AudioBuffer source;
    source.sampleRate = 22050;
    source.channels = 2;
    constexpr std::size_t sliceFrames = 11025u;
    source.samples.resize(sliceFrames * 4u * 2u);
    const std::array<double, 4> frequencies{220.0, 330.0, 440.0, 550.0};
    for (std::size_t slice = 0; slice < frequencies.size(); ++slice) {
        for (std::size_t frame = 0; frame < sliceFrames; ++frame) {
            const double phase = 2.0 * 3.14159265358979323846 * frequencies[slice]
                * static_cast<double>(frame) / source.sampleRate;
            const float sample = static_cast<float>(0.35 * std::sin(phase));
            const std::size_t index = (slice * sliceFrames + frame) * 2u;
            source.samples[index] = sample;
            source.samples[index + 1u] = sample;
        }
    }

    p.target = ventu::Target::Melody;
    p.bpm = 120;
    p.bars = 1;
    p.sourceMixPercent = 100;
    p.style = ventu::Style::BillionaireGoldenEra;
    const auto crateOrder = ventu::render(p, 0, {}, &source);
    const auto repeatedCrateOrder = ventu::render(p, 0, {}, &source);
    require(crateOrder.samples == repeatedCrateOrder.samples,
            "crate reassembly must be deterministic");
    p.style = ventu::Style::EastCoast;
    const auto sequentialOrder = ventu::render(p, 0, {}, &source);
    require(crateOrder.samples != sequentialOrder.samples,
            "Billionaire Golden Era must reassemble four source slices in 0-2-1-3 order");

    p.style = ventu::Style::BillionaireGoldenEra;
    const auto packDirectory = std::filesystem::temp_directory_path() / "ventusample-bge-pack";
    std::error_code cleanupError;
    std::filesystem::remove_all(packDirectory, cleanupError);
    const auto pack = ventu::generatePack(p, packDirectory);
    require(static_cast<bool>(pack), "Billionaire Golden Era pack export should succeed");
    std::ifstream manifest(packDirectory / "ventusample_manifest.json", std::ios::binary);
    const std::string manifestText((std::istreambuf_iterator<char>(manifest)),
                                   std::istreambuf_iterator<char>());
    require(manifestText.find("Billionaire Golden Era") != std::string::npos,
            "exported manifest must retain the shared Billionaire Golden Era profile name");
    require(manifestText.find("\"seed_streams\"") != std::string::npos,
            "each exported variation must record its derived random streams");
    require(manifestText.find("vhs-domain-mix32-mt19937-v1") != std::string::npos,
            "the seed derivation algorithm must be versioned in the manifest");
    std::filesystem::remove_all(packDirectory, cleanupError);
}

void testWaveAndPackExport() {
    const auto temp = std::filesystem::temp_directory_path() / "ventusample-tests";
    std::error_code ec;
    std::filesystem::remove_all(temp, ec);
    std::filesystem::create_directories(temp, ec);
    require(!ec, "test output directory should be created");

    ventu::Parameters p;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.bpm = 120;
    p.bars = 1;
    p.variations = 2;
    const auto audio = ventu::render(p, 0);
    std::string error;
    const auto wav = temp / "single.wav";
    const bool waveWritten = ventu::writeWave(wav, audio, error);
    require(waveWritten, "PCM16 WAV export should succeed");

    std::ifstream file(wav, std::ios::binary);
    std::array<char, 4> signature{};
    file.read(signature.data(), static_cast<std::streamsize>(signature.size()));
    const std::array<char, 4> riff{'R', 'I', 'F', 'F'};
    require(signature == riff, "exported WAV should have a RIFF signature");
    const auto imported = ventu::loadWave(wav, error);
    require(error.empty(), "exported WAV should import without errors");
    require(imported.channels == 2, "WAV importer should preserve stereo channels");
    require(imported.frames() == audio.frames(), "WAV importer should preserve frame count");

    p.sourceSamplePath = wav.string();
    p.sourceMixPercent = 100;
    const auto chopped = ventu::render(p, 0, {}, &imported);
    require(chopped.samples.size() == audio.samples.size(), "sample chops should preserve target loop length");
    require(chopped.samples != audio.samples, "source chop layer should alter the rendered mix");

    p.sourceChopSteps = 8;
    const auto eighthNoteChops = ventu::render(p, 0, {}, &imported);
    const auto repeatedEighthNoteChops = ventu::render(p, 0, {}, &imported);
    require(eighthNoteChops.samples == repeatedEighthNoteChops.samples,
            "8-cut source grid should remain deterministic");
    require(eighthNoteChops.samples != chopped.samples,
            "8-cut source grid should change the actual source reconstruction");
    p.sourceChopSteps = 4;

    const auto pack = temp / "pack";
    const auto batch = ventu::generatePack(p, pack);
    require(static_cast<bool>(batch), "sample pack generation should succeed");
    require(batch.cadence.size() == batch.files.size(), "every exported loop should carry a cadence report");
    require(batch.cadence.front().valid && batch.cadence.front().analyzed &&
            batch.cadence.front().gridAccuracyPercent >= 99.0,
            "generated loops should expose high-accuracy event-grid diagnostics");
    require(batch.files.size() == 2, "two variations should export two loop files");
    require(batch.files.front().filename().string().find("_C_Minor_") != std::string::npos,
            "tonal loop filenames should include the selected root and minor mode");
    require(std::filesystem::exists(pack / "ventusample_manifest.json"), "sample pack should include a manifest");
    std::ifstream manifest(pack / "ventusample_manifest.json", std::ios::binary);
    const std::string json((std::istreambuf_iterator<char>(manifest)), std::istreambuf_iterator<char>());
    require(json.find("ventusample.pack.v2") != std::string::npos, "manifest should use the v2 schema id");
    require(json.find("\"musical_key\": \"C Minor\"") != std::string::npos,
            "manifest should export a readable musical key label");
    require(json.find("\"mode_family\": \"minor\"") != std::string::npos,
            "manifest should classify the selected scale as minor");
    require(json.find("East Coast") != std::string::npos, "manifest should record the selected style");
    require(json.find("single.wav") != std::string::npos, "manifest should identify the imported source by basename");
    require(json.find("density_percent") != std::string::npos, "manifest should include the full parameter snapshot");
    require(json.find("source_chop_steps") != std::string::npos,
            "manifest should include the selected source chop grid");
    require(json.find("variations") != std::string::npos, "manifest should include the variation count");
    require(json.find("bus_compression_ratio") != std::string::npos, "manifest should include bus compression settings");
    require(json.find("audio_format") != std::string::npos, "manifest should declare its output format");
    require(json.find("crest_db") != std::string::npos, "manifest should include crest measurements");
    auto stochasticParameters = p;
    stochasticParameters.variations = 1;
    stochasticParameters.stochasticEnabled = true;
    stochasticParameters.stochasticIntensityPercent = 55;
    stochasticParameters.stochasticTriggerMode = 0;
    const auto stochasticPack = ventu::generatePack(stochasticParameters, temp / "stochastic-pack");
    require(static_cast<bool>(stochasticPack), "stochastic-enabled export should succeed");
    std::ifstream stochasticManifestFile(
        temp / "stochastic-pack" / "ventusample_manifest.json", std::ios::binary);
    const std::string stochasticManifest(
        (std::istreambuf_iterator<char>(stochasticManifestFile)),
        std::istreambuf_iterator<char>());
    require(stochasticManifest.find("\"stochastic_enabled\": true") != std::string::npos,
            "manifest must record that stochastic routing was enabled");
    require(stochasticManifest.find("\"stochastic_intensity_percent\": 55") != std::string::npos,
            "manifest must record stochastic intensity");
    require(stochasticManifest.find("\"stochastic_trigger_mode\": \"file\"") != std::string::npos,
            "manifest must record the trigger mode");
    require(stochasticManifest.find("\"inter_sample_peak_estimate\":") != std::string::npos,
            "manifest must record the four-times inter-sample peak estimate");
    require(stochasticManifest.find("\"stochastic_routes\": [") != std::string::npos,
            "each exported file must include its selected route list");
    std::string stochasticReadError;
    const auto baselineAudio = ventu::loadWave(batch.files.front(), stochasticReadError);
    require(stochasticReadError.empty(), "baseline WAV should remain readable");
    const auto stochasticAudio = ventu::loadWave(stochasticPack.files.front(), stochasticReadError);
    require(stochasticReadError.empty(), "stochastic WAV should remain readable");
    require(stochasticAudio.samples != baselineAudio.samples,
            "stochastic routing must alter the actual exported audio samples");

    const auto duplicatePack = ventu::generatePack(p, pack);
    require(!duplicatePack && !duplicatePack.error.empty(), "existing pack should never be silently overwritten");

    const auto collision = temp / "collision";
    std::filesystem::create_directories(collision, ec);
    require(!ec, "collision test directory should be created");
    std::filesystem::copy_file(batch.files.front(), collision / batch.files.front().filename(),
                               std::filesystem::copy_options::overwrite_existing, ec);
    require(!ec, "collision fixture should be created");
    const auto collisionResult = ventu::generatePack(p, collision);
    require(!collisionResult, "existing audio file should block the whole pack before rendering");
    require(!std::filesystem::exists(collision / "ventusample_manifest.json"),
            "failed preflight should not create a partial manifest");
    require(std::filesystem::is_regular_file(collision / batch.files.front().filename()),
            "failed preflight must preserve the user's existing audio file");

    p.target = ventu::Target::OneShotKit;
    p.variations = 1;
    const auto kit = ventu::generatePack(p, temp / "kit");
    require(static_cast<bool>(kit), "one-shot kit generation should succeed");
    require(kit.cadence.size() == kit.files.size() && !kit.cadence.front().analyzed,
            "one-shot exports should mark loop cadence as not applicable");
    require(kit.files.size() == 8, "one-shot kit should contain eight separate hits");
    bool hasUnpitchedKick = false;
    bool hasKeyedBass = false;
    for (const auto& filePath : kit.files) {
        const auto filename = filePath.filename().string();
        if (filename.find("_v1_kick.wav") != std::string::npos &&
            filename.find("_C_") == std::string::npos) hasUnpitchedKick = true;
        if (filename.find("_C_v1_bass.wav") != std::string::npos) hasKeyedBass = true;
    }
    require(hasUnpitchedKick, "unpitched drum one-shots must not receive a false key tag");
    require(hasKeyedBass, "pitched one-shots should carry their note name in the filename");

    auto majorParameters = p;
    majorParameters.target = ventu::Target::Melody;
    majorParameters.variations = 1;
    majorParameters.rootNote = 9;
    majorParameters.scale = ventu::Scale::Major;
    const auto majorPack = ventu::generatePack(majorParameters, temp / "major");
    require(static_cast<bool>(majorPack), "major-key sample export should succeed");
    require(majorPack.files.front().filename().string().find("_A_Major_") != std::string::npos,
            "major-key export filenames should include the major label");
    // Keep the deterministic pack fixture for the independent schema-shape test.
}
}

void testMidiExport() {
    ventu::Parameters p;
    p.target = ventu::Target::FullLoop;
    p.bpm = 120;
    p.bars = 1;
    p.variations = 1;
    p.sampleRate = 22050;
    p.lowPassHz = 10000;
    p.microHumanize = false;
    const auto audio = ventu::render(p, 0);
    require(!audio.midiNotes.empty(), "render should expose scheduled MIDI note events");

    const auto directory = std::filesystem::temp_directory_path() / "ventusample-midi-export-test";
    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    std::filesystem::create_directories(directory, ec);
    require(!ec, "MIDI test directory should be created");

    std::string error;
    const auto firstPath = directory / "first.mid";
    const auto repeatedPath = directory / "repeated.mid";
    const auto otherTempoPath = directory / "other-tempo.mid";
    require(ventu::writeMidi(firstPath, audio, p.bpm, error), "standard MIDI file should be written");
    require(ventu::writeMidi(repeatedPath, audio, p.bpm, error), "repeat MIDI file should be written");
    require(ventu::writeMidi(otherTempoPath, audio, 100, error), "MIDI with another tempo should be written");

    const auto bytes = [](const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<char>(std::istreambuf_iterator<char>(stream),
                                 std::istreambuf_iterator<char>());
    };
    const auto firstBytes = bytes(firstPath);
    require(firstBytes.size() > 32u, "MIDI track should contain note events");
    const std::string firstText(firstBytes.begin(), firstBytes.end());
    require(firstText.find("MThd") == 0u, "export should use the Standard MIDI File header");
    require(firstText.find("MTrk") != std::string::npos, "export should contain a MIDI track chunk");
    require(firstBytes == bytes(repeatedPath), "fixed seed should produce byte-identical MIDI");
    require(firstBytes != bytes(otherTempoPath), "tempo change should alter MIDI tempo metadata");

    auto invalid = audio;
    invalid.midiNotes.front().note = 200;
    require(!ventu::writeMidi(directory / "invalid.mid", invalid, p.bpm, error),
            "invalid MIDI note numbers should be rejected");

    p.exportMidi = true;
    const auto pack = ventu::generatePack(p, directory / "pack");
    require(static_cast<bool>(pack), "MIDI-enabled pack export should succeed");
    require(pack.files.size() == 1u && pack.midiFiles.size() == 1u,
            "one variation should export one WAV and one MIDI file");
    std::ifstream manifestFile(directory / "pack" / "ventusample_manifest.json", std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(manifestFile)),
                               std::istreambuf_iterator<char>());
    require(std::filesystem::is_regular_file(pack.midiFiles.front()),
            "pack export should create a MIDI sidecar next to the WAV");
    require(manifest.find("\"export_midi\"") == std::string::npos,
            "MIDI sidecars must not change the published v2 manifest contract");

    std::filesystem::remove_all(directory, ec);
}


void testStereoMetering() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {
        0.5f, -0.25f, -0.5f, 0.25f,
        0.5f, -0.25f, -0.5f, 0.25f
    };
    const auto stats = ventu::measure(audio);
    require(std::abs(stats.leftRms - 0.5) < 1.0e-9,
            "stereo meter should calculate the left-channel RMS independently");
    require(std::abs(stats.rightRms - 0.25) < 1.0e-9,
            "stereo meter should calculate the right-channel RMS independently");
    require(stats.stereoCorrelation < -0.999999,
            "stereo meter should retain the anti-phase channel correlation");
}

std::string readBinaryFile(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    require(static_cast<bool>(stream), "test WAV should be readable");
    return std::string(std::istreambuf_iterator<char>(stream),
                       std::istreambuf_iterator<char>());
}

void testTpdfDitherIsDeterministic() {
    const auto directory = std::filesystem::temp_directory_path() / "ventusample-dither-tests";
    std::error_code errorCode;
    std::filesystem::remove_all(directory, errorCode);
    std::filesystem::create_directories(directory, errorCode);
    require(!errorCode, "dither test directory should be created");

    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.assign(4096u, 0.00008f);

    ventu::WavExportOptions options;
    options.tpdfDither = true;
    options.ditherSeed = 0x13579BDFu;
    ventu::WavExportMetadata firstMetadata;
    ventu::WavExportMetadata repeatedMetadata;
    std::string message;
    require(ventu::writeWave(directory / "first.wav", audio, message, options, &firstMetadata),
            "first dithered WAV should be written");
    require(ventu::writeWave(directory / "repeated.wav", audio, message, options, &repeatedMetadata),
            "repeated dithered WAV should be written");
    require(firstMetadata.ditherSeed == options.ditherSeed &&
            repeatedMetadata.ditherSeed == options.ditherSeed,
            "WAV metadata should preserve the selected deterministic dither seed");
    require(readBinaryFile(directory / "first.wav") ==
            readBinaryFile(directory / "repeated.wav"),
            "the same TPDF seed should produce byte-identical PCM16 output");

    options.ditherSeed += 1u;
    require(ventu::writeWave(directory / "alternate.wav", audio, message, options),
            "alternate-seed WAV should be written");
    require(readBinaryFile(directory / "first.wav") !=
            readBinaryFile(directory / "alternate.wav"),
            "a different TPDF seed should change quantization noise");

    std::filesystem::remove_all(directory, errorCode);
}

void testPeakNormalizationIsOptInAndRecorded() {
    const auto directory = std::filesystem::temp_directory_path() / "ventusample-normalization-tests";
    std::error_code errorCode;
    std::filesystem::remove_all(directory, errorCode);
    std::filesystem::create_directories(directory, errorCode);
    require(!errorCode, "normalization test directory should be created");

    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {
        0.25f, -0.125f, -0.25f, 0.125f,
        0.25f, -0.125f, -0.25f, 0.125f
    };

    std::string message;
    ventu::WavExportMetadata untouchedMetadata;
    require(ventu::writeWave(directory / "un-normalized.wav", audio, message, {},
                             &untouchedMetadata),
            "default WAV export should succeed");
    require(!untouchedMetadata.normalized && !untouchedMetadata.normalizationSkipped,
            "normalization must remain disabled unless explicitly selected");

    ventu::WavExportOptions options;
    options.normalizePeak = true;
    options.targetPeakDbfs = -6.0;
    ventu::WavExportMetadata normalizedMetadata;
    require(ventu::writeWave(directory / "normalized.wav", audio, message, options,
                             &normalizedMetadata),
            "explicitly normalized WAV export should succeed");
    require(normalizedMetadata.normalized && !normalizedMetadata.normalizationSkipped,
            "WAV metadata should record an applied peak-normalization pass");

    std::string importError;
    const auto normalizedAudio = ventu::loadWave(directory / "normalized.wav", importError);
    require(importError.empty(), "normalized WAV should import without errors");
    const auto outputStats = ventu::measure(normalizedAudio);
    const double expectedPeak = std::pow(10.0, -6.0 / 20.0);
    require(std::abs(outputStats.peak - expectedPeak) < 0.001,
            "normalized output should reach the selected -6 dBFS sample-peak target");

    ventu::AudioBuffer silence;
    silence.sampleRate = 48000;
    silence.channels = 2;
    silence.samples.assign(16u, 0.0f);
    ventu::WavExportMetadata silenceMetadata;
    require(ventu::writeWave(directory / "silence.wav", silence, message, options,
                             &silenceMetadata),
            "silent input should remain a valid WAV export");
    require(!silenceMetadata.normalized && silenceMetadata.normalizationSkipped,
            "peak normalization must be explicitly skipped for digital silence");

    std::filesystem::remove_all(directory, errorCode);
}

void testBatchCancellationRemovesOnlyCurrentPackOutputs() {
    std::error_code errorCode;
    const auto root = std::filesystem::temp_directory_path() / "ventusample-cancel-progress-test";
    std::filesystem::remove_all(root, errorCode);
    errorCode.clear();
    std::filesystem::create_directories(root, errorCode);
    require(!errorCode, "cancellation test directory should be created");

    const auto runScenario = [&](ventu::Target target, const char* folderName,
                                 std::size_t expectedTotal) {
        const auto directory = root / folderName;
        std::filesystem::create_directories(directory, errorCode);
        require(!errorCode, "scenario output directory should be created");

        // A pre-existing, unrelated file must survive cancellation.
        const auto sentinel = directory / "keep-me.txt";
        {
            std::ofstream keep(sentinel, std::ios::binary);
            keep << "belongs to the user";
        }
        require(std::filesystem::exists(sentinel), "sentinel file should exist before rendering");

        ventu::Parameters parameters;
        parameters.target = target;
        parameters.sampleRate = 22050;
        parameters.lowPassHz = 10000;
        parameters.bpm = 120;
        parameters.bars = 1;
        parameters.variations = target == ventu::Target::OneShotKit ? 1 : 3;
        parameters.exportMidi = target != ventu::Target::OneShotKit;

        std::atomic_bool cancelRequested{false};
        std::size_t callbackCount = 0;
        const auto result = ventu::generatePack(
            parameters, directory, &cancelRequested,
            [&](std::size_t completed, std::size_t total) {
                ++callbackCount;
                require(total == expectedTotal, "progress total should equal planned WAV exports");
                require(completed == callbackCount, "progress should advance once per completed WAV");
                if (completed == 1u) cancelRequested.store(true, std::memory_order_relaxed);
            });

        require(result.cancelled, "the generator should report a cooperative cancellation");
        require(result.error.empty(), "a user cancellation should not be reported as a render error");
        require(result.completedFiles == 1u, "the cancelled result should retain honest completed-work count");
        require(result.totalFiles == expectedTotal, "the cancelled result should retain its planned total");
        require(result.files.empty() && result.midiFiles.empty(),
                "cancelled output paths must not be presented as a completed pack");
        require(callbackCount == 1u, "progress callback should fire for the completed WAV only");
        require(std::filesystem::exists(sentinel), "cancellation must preserve unrelated user files");
        std::size_t remaining = 0;
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.path() != sentinel) ++remaining;
        }
        require(remaining == 0u, "partial WAV/MIDI files must be removed and no manifest published");
    };

    runScenario(ventu::Target::FullLoop, "loop", 3u);
    runScenario(ventu::Target::OneShotKit, "oneshots", 8u);

    std::filesystem::remove_all(root, errorCode);
}

int main() {
    testValidation();
    testLivingInstrumentForgeFeedsTheMainRenderer();
    testDeterministicRender();
    testSeedDomainsAreStableAndIndependent();
    testPhraseGridAndSwing();
    testCadenceGridAudit();
    testInterSamplePeakEstimate();
    testStereoMetering();
    testTpdfDitherIsDeterministic();
    testPeakNormalizationIsOptInAndRecorded();
    testBillionaireGoldenEraProfile();
    testWaveAndPackExport();
    testMidiExport();
    testBatchCancellationRemovesOnlyCurrentPackOutputs();
    std::cout << "VentuSample generator tests passed.\n";
    return 0;
}
