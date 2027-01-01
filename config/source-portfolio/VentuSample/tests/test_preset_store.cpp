#include "preset_store.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    ventu::Parameters source;
    source.style = ventu::Style::GUnit;
    source.target = ventu::Target::Drums;
    source.scale = ventu::Scale::Dorian;
    source.sampler = ventu::Sampler::MPC2500;
    source.timbre = ventu::Timbre::Brass;
    source.bpm = 150;
    source.rootNote = 9;
    source.bars = 8;
    source.variations = 4;
    source.seed = 98765;
    source.swingPercent = 62;
    source.densityPercent = 81;
    source.gritPercent = 33;
    source.saturationPercent = 46;
    source.stereoPercent = 70;
    source.highPassHz = 38;
    source.lowPassHz = 15000;
    source.sampleRate = 48000;
    source.stochasticIntensityPercent = 57;
    source.stochasticTriggerMode = 1;
    source.stochasticTopology = 2;
    source.stochasticPluginMask = 0x35u;
    source.stochasticEnabled = true;
    source.exportMidi = true;
    source.sourceChopSteps = 16;

    QString error;
    QString name;
    ventu::Parameters restored;
    restored.seed = 1234;
    restored.exportMidi = true;
    const auto portable = ventu::presets::toJson(source, "Harlem 150", false);
    require(!portable.value("parameters").toObject().contains("seed"),
            "seed must be omitted by default");
    require(ventu::presets::fromJson(portable, restored, restored, name, error),
            "portable preset should load");
    require(name == "Harlem 150", "preset name should round trip");
    require(restored.seed == 1234, "portable preset should preserve the current seed");

    require(!portable.value("parameters").toObject().contains("export_midi"),
            "application MIDI preference must not alter the strict preset v1 schema");
    require(restored.bpm == source.bpm && restored.rootNote == source.rootNote,
            "musical settings should round trip");
    require(restored.style == source.style && restored.target == source.target
            && restored.scale == source.scale && restored.sampler == source.sampler,
            "enum selections should round trip");
    require(restored.exportMidi,
            "loading a portable preset must preserve the application-wide MIDI preference");
    require(restored.sourceChopSteps == source.sourceChopSteps,
            "source chop grid should round trip in a preset");
    require(restored.stochasticPluginMask == source.stochasticPluginMask
            && restored.stochasticTopology == source.stochasticTopology,
            "stochastic routing settings should round trip");
    require(restored.livingEnhancementEnabled == source.livingEnhancementEnabled
            && restored.livingWarmthPercent == source.livingWarmthPercent
            && restored.livingTransientPunchPercent == source.livingTransientPunchPercent
            && restored.livingStereoWidthPercent == source.livingStereoWidthPercent
            && restored.livingDeHarshPercent == source.livingDeHarshPercent,
            "Living Audio Enhancement controls should round trip in preset v1");

    ventu::Parameters proceduralSource = source;
    proceduralSource.timbre = ventu::Timbre::Procedural;
    proceduralSource.proceduralInstrumentPath =
        "examples/procedural-instruments/velvet-rhodes-reference.vti";
    const auto proceduralJson = ventu::presets::toJson(
        proceduralSource, "Velvet Rhodes", true);
    const auto proceduralValues = proceduralJson.value("parameters").toObject();
    require(proceduralValues.value("timbre").toString() == "Procedural",
            "procedural timbre identity should be serialized");
    require(proceduralValues.value("procedural_instrument_path").toString()
                == QString::fromStdString(proceduralSource.proceduralInstrumentPath),
            "procedural recipe path should be serialized");

    ventu::Parameters proceduralRestored;
    require(ventu::presets::fromJson(
                proceduralJson, source, proceduralRestored, name, error),
            "procedural instrument preset should load");
    require(proceduralRestored.timbre == ventu::Timbre::Procedural
            && proceduralRestored.proceduralInstrumentPath
                == proceduralSource.proceduralInstrumentPath,
            "procedural timbre and recipe path should round trip");

    auto legacyProceduralJson = proceduralJson;
    auto legacyValues = legacyProceduralJson.value("parameters").toObject();
    legacyValues.remove("procedural_instrument_path");
    legacyProceduralJson.insert("parameters", legacyValues);
    ventu::Parameters legacyRestored = proceduralSource;
    require(ventu::presets::fromJson(
                legacyProceduralJson, source, legacyRestored, name, error),
            "older procedural preset without a recipe path should remain readable");
    require(legacyRestored.proceduralInstrumentPath.empty(),
            "missing legacy recipe path should clear stale selection");

    auto firstChoices = portable;
    auto firstValues = firstChoices.value("parameters").toObject();
    firstValues.insert("style", "Boom Bap");
    firstValues.insert("target", "Full Loop");
    firstValues.insert("scale", "Natural Minor");
    firstValues.insert("sampler", "Clean");
    firstValues.insert("timbre", "Keys");
    firstChoices.insert("parameters", firstValues);
    ventu::Parameters firstChoiceResult;
    require(ventu::presets::fromJson(firstChoices, source, firstChoiceResult, name, error),
            "first enum choices should load");
    require(firstChoiceResult.style == ventu::Style::BoomBap
            && firstChoiceResult.target == ventu::Target::FullLoop
            && firstChoiceResult.scale == ventu::Scale::NaturalMinor
            && firstChoiceResult.sampler == ventu::Sampler::Clean
            && firstChoiceResult.timbre == ventu::Timbre::Keys,
            "first enum choices should round trip");

    const auto fixed = ventu::presets::toJson(source, "Fixed seed", true);
    ventu::Parameters fixedResult;
    require(ventu::presets::fromJson(fixed, source, fixedResult, name, error),
            "fixed-seed preset should load");
    require(fixedResult.seed == source.seed, "explicit seed should round trip");
    require(fixedResult.exportMidi,
            "loading a fixed preset must preserve the application-wide MIDI preference");

    auto broken = fixed;
    broken.insert("schema", "ventusample.preset.v99");
    require(!ventu::presets::fromJson(broken, source, fixedResult, name, error),
            "unknown schema must be rejected");

    auto invalid = portable;
    auto values = invalid.value("parameters").toObject();
    values.insert("bpm", 999);
    invalid.insert("parameters", values);
    require(!ventu::presets::fromJson(invalid, source, fixedResult, name, error),
            "out-of-range BPM must be rejected");

    QTemporaryDir directory;
    require(directory.isValid(), "temporary directory should be available");
    const QString path = directory.filePath("harlem.json");
    require(ventu::presets::saveToFile(path, "Harlem 150", source, true, error),
            "preset should save atomically");
    ventu::Parameters loaded;
    require(ventu::presets::loadFromFile(path, source, loaded, name, error),
            "saved preset should reload");
    require(loaded.seed == source.seed && loaded.bpm == source.bpm,
            "saved preset values should remain intact");

    struct HipHopPresetExpectation {
        const char* file;
        ventu::Style style;
        int bpm;
    };
    const HipHopPresetExpectation hipHopPresets[] = {
        {"east-coast-pocket-93.json", ventu::Style::EastCoast, 93},
        {"boom-bap-crate-88.json", ventu::Style::BoomBap, 88},
        {"g-unit-knock-93.json", ventu::Style::GUnit, 93},
        {"golden-era-chop-90.json", ventu::Style::BillionaireGoldenEra, 90}
    };
    for (const auto& expected : hipHopPresets) {
        ventu::Parameters currentPreset;
        ventu::Parameters loadedPreset;
        QString loadedPresetName;
        const QString path = QStringLiteral("examples/hip-hop-presets/")
            + QString::fromLatin1(expected.file);
        const bool presetLoaded = ventu::presets::loadFromFile(
            path, currentPreset, loadedPreset, loadedPresetName, error);
        if (!presetLoaded) {
            std::cerr << "Preset " << path.toStdString()
                      << " failed to load: " << error.toStdString() << '\n';
        }
        require(presetLoaded, "hip-hop starter preset should validate and load");
        require(loadedPreset.style == expected.style && loadedPreset.bpm == expected.bpm,
                "hip-hop starter preset should preserve its style and pocket");
    }

    std::cout << "VentuSample preset tests passed.\n";
    return 0;
}
