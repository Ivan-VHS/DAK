#include "generator.hpp"
#include "procedural_instrument.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

const std::string validRecipe = R"(VENTU_INSTRUMENT_V1
id=velvet-rhodes-test
name=Velvet Rhodes Test
family=keyboard
partials=16
inharmonicity=0.0011
spectral_tilt=1.06
attack_ms=3.2
decay_ms=1120
sustain=0.34
release_ms=430
transient=0.12
noise=0.016
body=0.68
breath=0.003
vibrato_cents=1.2
vibrato_hz=5.2
drift_cents=1.8
detune_cents=5
stereo_spread=0.38
)";

void writeText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    require(static_cast<bool>(file), "temporary VTI file should open");
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    require(static_cast<bool>(file), "temporary VTI recipe should be written");
}

void testBundledRecipesLoad() {
    const std::array<const char*, 8> recipes{
        "felt-piano-reference.vti",
        "velvet-rhodes-reference.vti",
        "glass-celesta-reference.vti",
        "ember-pluck-reference.vti",
        "bowed-halo-reference.vti",
        "brass-bloom-reference.vti",
        "air-choir-reference.vti",
        "warm-organ-reference.vti"
    };

    for (const char* recipe : recipes) {
        ventu::ProceduralInstrument instrument;
        std::string message;
        const auto path = std::filesystem::path("examples")
            / "procedural-instruments" / recipe;
        require(ventu::loadProceduralInstrument(path, instrument, message),
                "every bundled procedural instrument recipe should satisfy the VTI contract");
        require(message.empty(), "bundled recipe should not produce a diagnostic");
    }
}

void testValidRecipeLoads() {
    const auto directory = std::filesystem::temp_directory_path() / "ventu-procedural-instrument-tests";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    require(!error, "temporary recipe directory should be available");
    const auto path = directory / "valid.vti";
    writeText(path, validRecipe);

    ventu::ProceduralInstrument instrument;
    std::string message;
    require(ventu::loadProceduralInstrument(path, instrument, message),
            "valid versioned recipe should load");
    require(message.empty(), "valid recipe should not produce a diagnostic");
    require(instrument.id == "velvet-rhodes-test", "recipe ID should be preserved");
    require(instrument.partials == 16, "partial count should be preserved");
    require(std::abs(instrument.vibratoCents - 1.2) < 1e-9,
            "decimal fields should use locale-independent parsing");

    std::filesystem::remove_all(directory, error);
}

void testMalformedRecipesFailClosed() {
    const auto directory = std::filesystem::temp_directory_path() / "ventu-procedural-invalid-tests";
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    std::filesystem::create_directories(directory, error);
    require(!error, "invalid-recipe directory should be available");
    const auto path = directory / "invalid.vti";

    ventu::ProceduralInstrument instrument;
    std::string message;

    writeText(path, validRecipe + "unknown_field=1\n");
    require(!ventu::loadProceduralInstrument(path, instrument, message),
            "unknown recipe fields must be rejected");

    std::string duplicate = validRecipe;
    duplicate += "partials=8\n";
    writeText(path, duplicate);
    require(!ventu::loadProceduralInstrument(path, instrument, message),
            "duplicate recipe fields must be rejected");

    std::string outOfRange = validRecipe;
    const auto location = outOfRange.find("partials=16");
    require(location != std::string::npos, "test fixture should contain partial count");
    outOfRange.replace(location, std::string("partials=16").size(), "partials=25");
    writeText(path, outOfRange);
    require(!ventu::loadProceduralInstrument(path, instrument, message),
            "out-of-range partial counts must be rejected");

    std::string nonFinite = validRecipe;
    const auto decimal = nonFinite.find("inharmonicity=0.0011");
    require(decimal != std::string::npos, "test fixture should contain inharmonicity");
    nonFinite.replace(decimal, std::string("inharmonicity=0.0011").size(), "inharmonicity=nan");
    writeText(path, nonFinite);
    require(!ventu::loadProceduralInstrument(path, instrument, message),
            "non-finite numeric values must be rejected");

    writeText(path, "VENTU_INSTRUMENT_V2\n");
    require(!ventu::loadProceduralInstrument(path, instrument, message),
            "unknown recipe versions must be rejected");

    std::filesystem::remove_all(directory, error);
}

void testVoiceIsSeededAndFinite() {
    ventu::ProceduralInstrument instrument;
    std::string message;
    const auto directory = std::filesystem::temp_directory_path() / "ventu-procedural-voice-tests";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    const auto path = directory / "voice.vti";
    writeText(path, validRecipe);
    require(ventu::loadProceduralInstrument(path, instrument, message),
            "voice test profile should load");

    ventu::AudioBuffer first;
    first.sampleRate = 48000;
    first.channels = 2;
    first.samples.assign(48000u * 2u, 0.0F);
    auto repeated = first;
    auto alternate = first;

    std::mt19937 firstRandom(0x12345678u);
    std::mt19937 repeatedRandom(0x12345678u);
    std::mt19937 alternateRandom(0x12345679u);
    ventu::addProceduralTone(first, 0u, 220.0, 0.9, 0.28, -0.15, 0.8,
                             instrument, firstRandom);
    ventu::addProceduralTone(repeated, 0u, 220.0, 0.9, 0.28, -0.15, 0.8,
                             instrument, repeatedRandom);
    ventu::addProceduralTone(alternate, 0u, 220.0, 0.9, 0.28, -0.15, 0.8,
                             instrument, alternateRandom);

    require(first.samples == repeated.samples,
            "the same voice seed must produce identical audio samples");
    require(first.samples != alternate.samples,
            "a different voice seed must alter the expressive voice realization");
    const auto stats = ventu::measure(first);
    require(std::isfinite(stats.peak) && stats.peak > 0.0 && stats.peak < 1.0,
            "procedural voice should produce finite non-clipping audio");

    std::filesystem::remove_all(directory, error);
}

void testRendererUsesProceduralInstrument() {
    const auto directory = std::filesystem::temp_directory_path() / "ventu-procedural-render-tests";
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    std::filesystem::create_directories(directory, error);
    const auto path = directory / "render.vti";
    writeText(path, validRecipe);

    ventu::Parameters parameters;
    parameters.target = ventu::Target::Melody;
    parameters.timbre = ventu::Timbre::Procedural;
    parameters.proceduralInstrumentPath = path.string();
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.sourceMixPercent = 0;

    require(ventu::validate(parameters).empty(),
            "valid procedural recipe should pass the generator's parameter contract");
    const auto first = ventu::render(parameters, 0);
    const auto repeated = ventu::render(parameters, 0);
    require(!first.samples.empty(), "the native renderer should produce a procedural melody");
    require(first.samples == repeated.samples,
            "end-to-end procedural rendering must be deterministic for the same seed");

    const auto packDirectory = directory / "render-pack";
    const auto pack = ventu::generatePack(parameters, packDirectory);
    require(static_cast<bool>(pack),
            "the production pack exporter should render a procedural-instrument pack");
    std::ifstream manifestFile(packDirectory / "ventusample_manifest.json", std::ios::binary);
    require(static_cast<bool>(manifestFile), "procedural pack manifest should exist");
    const std::string manifest((std::istreambuf_iterator<char>(manifestFile)),
                               std::istreambuf_iterator<char>());
    require(manifest.find("\"procedural_instrument\"") != std::string::npos,
            "pack manifest should contain the procedural instrument provenance object");
    require(manifest.find("\"id\":\"velvet-rhodes-test\"") != std::string::npos,
            "pack manifest should identify the exact procedural instrument");
    require(manifest.find("\"recipe_file\":\"render.vti\"") != std::string::npos,
            "pack manifest should record the recipe filename without an absolute local path");
    require(manifest.find("\"stereo_spread\":") != std::string::npos,
            "pack manifest should preserve the full synthesis parameter set");

    ventu::Parameters invalid = parameters;
    invalid.proceduralInstrumentPath = (directory / "missing.vti").string();
    require(!ventu::validate(invalid).empty(),
            "missing recipe path should be rejected before rendering");
    require(ventu::render(invalid, 0).samples.empty(),
            "invalid procedural instrument must not silently fall back to a different timbre");

    std::filesystem::remove_all(directory, error);
}

} // namespace

int main() {
    testValidRecipeLoads();
    testBundledRecipesLoad();
    testMalformedRecipesFailClosed();
    testVoiceIsSeededAndFinite();
    testRendererUsesProceduralInstrument();
    std::cout << "VentuSample procedural instrument tests passed.\n";
    return 0;
}
