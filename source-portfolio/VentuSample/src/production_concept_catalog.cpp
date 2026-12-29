#include "production_concept_catalog.hpp"

#include "native_dsp/production_catalog_guard.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ventu {
namespace {

struct FamilySpec {
    std::string_view codePrefix;
    std::string_view name;
    std::vector<std::string_view> concepts;
};

std::vector<FamilySpec> makeFamilySpecs() {
    return {
        {"МИКРОГУМ", "Микро-гуманизация и грув", {
            "Micro-Timing Drift", "Velocity Humanizer", "Ghost Note Injector",
            "Swing Groove Shaper", "Pocket Shift", "Accent Variance",
            "Bar-to-Bar Fatigue", "Sub-Beat Rubato", "Attack Jitter",
            "Release Tail Variance", "Ensemble Spread"
        }},
        {"САТУРАЦИЯ", "Аналоговая сатурация и краски", {
            "Tape Hiss & Warmth", "Tube Triode Drive", "Transformer Core",
            "Console Summing", "Soft Knee Clipper", "Even Harmonic Boost",
            "Odd Harmonic Grit", "Preamp Overload", "Cassette Flutter",
            "Vinyl Crackle Layer", "Analog Glue"
        }},
        {"ДИНАМИКА", "Компрессия и динамика", {
            "Opto Leveler", "FET Fast Punch", "VCA Bus Glue", "Vari-Mu Smooth",
            "Multiband Control", "Transient Shaper", "Upward Compressor",
            "Parallel Smash", "Sidechain Ducker", "De-Esser Dynamic",
            "Brickwall Limiter"
        }},
        {"ЭКВАЛИЗАЦИЯ", "Эквализация и тональный баланс", {
            "Tilt EQ", "Dynamic Resonance Cut", "Air Shelf 16kHz",
            "Sub Tightener HPF", "Mid-Side Matrix EQ", "Formant Vowel Filter",
            "Linear Phase Clean", "Pultec Low Trick", "Notch Hum Killer",
            "Analog Curve Match", "Presence Lift"
        }},
        {"ПРОСТРАНСТВО", "Реверберация и пространство", {
            "Plate Vintage", "Spring Tank", "Chamber Room", "Hall Epic",
            "Shimmer Pitch Tail", "Convolution IR", "Early Reflections",
            "Gated 80s Verb", "Reverse Swell", "Ducked Verb",
            "Haas Stereo Widener"
        }},
        {"ЗАДЕРЖКИ", "Дилеи и эхо-системы", {
            "Tape Echo Warble", "BBD Analog Delay", "Ping-Pong Stereo",
            "Slapback Vocal", "Dotted Eighth Sync", "Granular Cloud Delay",
            "Pitch-Shifted Feedback", "Dub Filter Delay", "Multi-Tap Rhythm",
            "Diffused Echo", "Freeze Buffer"
        }},
        {"МОДУЛЯЦИЯ", "Модуляция и движение", {
            "Chorus Lush 4-Voice", "Flanger Jet", "Phaser 6-Stage",
            "Tremolo Pan", "Vibrato Pitch", "Rotary Leslie", "Auto-Pan Sync",
            "Ring Mod Metallic", "Frequency Shifter", "Stereo Detune",
            "Bit-Drift LFO"
        }},
        {"СЭМПЛЕР", "Сэмплерный движок и чоппинг", {
            "Auto-Slice Transient", "Zero-Cross Snap", "Pitch-Lock Stretch",
            "Granular Scrub", "Loop Crossfade", "Reverse Flip",
            "Choke Group Manager", "Layer Velocity Switch", "Round-Robin Pool",
            "Formant Shift Sample", "Resample Bake"
        }},
        {"УДАРНЫЕ", "Барабанный синтез и перкуссия", {
            "Kick Sub Synth", "Snare Noise Snap", "Hi-Hat Metallic FM",
            "Clap Multi-Burst", "Rimshot Wood", "Tom Pitch Env", "Shaker Grain",
            "Crash Shimmer", "808 Glide Bass", "Drum Bus Crush",
            "Transient Layerer"
        }},
        {"БАСИЛОУЭНД", "Бас и контроль низких частот", {
            "Sub Sine Anchor", "Mono Maker Below 120Hz", "Bass Harmonic Exciter",
            "Glide Portamento", "Sidechain Phase Lock", "Reese Detune Bass",
            "Acoustic Upright Model", "Low-End Saturation", "Phase Align Kick-Bass",
            "Sub Drop Generator", "Bass Dynamic EQ"
        }},
        {"ЛОУФАЙДЕГР", "Деградация, глитч и лоу-фай", {
            "Bitcrusher Smooth", "Sample Rate Reducer", "Stutter Buffer",
            "Tape Stop Brake", "Dropout Simulator", "Glitch Slice Repeat",
            "Codec Artifact Sim", "Radio Bandpass", "Pitch Dropper",
            "Reverse Grain Burst", "Vinyl Warp"
        }},
        {"МАСТЕРИНГ", "Мастеринг, анализ и контроль", {
            "LUFS Meter K-Weight", "True Peak Scanner", "Stereo Correlation",
            "Spectrum Analyzer 1/3", "Goniometer Phase", "Dynamic Range (DR)",
            "DC Offset Remover", "Fade In/Out Curves", "A/B Level Match",
            "Stem Group Check", "Export QC Report", "Dither Triangular"
        }}
    };
}

ProductionConceptStatus statusFor(std::string_view name, std::string& evidence) {
    if (name == "LUFS Meter K-Weight") {
        evidence = "src/audio_loudness.cpp:analyzeIntegratedLoudness (K-weighted BS.1770 gating)";
        return ProductionConceptStatus::Implemented;
    }
    if (name == "True Peak Scanner") {
        evidence = "src/mastering.cpp:masterAudio (windowed-sinc true-peak analysis)";
        return ProductionConceptStatus::Implemented;
    }
    if (name == "Stereo Correlation") {
        evidence = "src/stereo_phase.cpp:analyzeStereoPhase (windowed correlation report)";
        return ProductionConceptStatus::Implemented;
    }
    if (name == "DC Offset Remover") {
        evidence = "src/mastering.cpp:masterAudio (optional per-channel DC removal)";
        return ProductionConceptStatus::Implemented;
    }
    if (name == "Dither Triangular") {
        evidence = "src/generator.cpp:writeWave (seeded triangular-probability-density dither)";
        return ProductionConceptStatus::Implemented;
    }

    if (name == "Micro-Timing Drift" || name == "Velocity Humanizer" ||
        name == "Ghost Note Injector" || name == "Swing Groove Shaper") {
        evidence = "src/generator.cpp:render (seeded onset jitter, step swing, per-hit level variation and ghost snare; not a full MIDI velocity map or the workbook range/profile)";
        return ProductionConceptStatus::PartiallyCovered;
    }

    return ProductionConceptStatus::CatalogOnly;
}

std::vector<ProductionConcept> buildCatalog() {
    std::vector<ProductionConcept> concepts;
    const auto families = makeFamilySpecs();
    concepts.reserve(133u);

    for (const auto& family : families) {
        for (std::size_t index = 0u; index < family.concepts.size(); ++index) {
            const auto number = index + 1u;
            const std::string suffix = number < 10u
                ? "0" + std::to_string(number)
                : std::to_string(number);
            const auto name = family.concepts[index];
            std::string evidence;
            const auto status = statusFor(name, evidence);
            concepts.push_back({
                std::string(family.codePrefix) + "-" + suffix,
                std::string(name),
                std::string(family.name),
                status,
                std::move(evidence)
            });
        }
    }

    return concepts;
}

} // namespace

const std::vector<ProductionConcept>& productionConceptCatalog() {
    static const std::vector<ProductionConcept> concepts = buildCatalog();
    return concepts;
}

const ProductionConcept* findProductionConcept(std::string_view codeOrName) {
    if (codeOrName.empty() || codeOrName.find('/') != std::string_view::npos ||
        codeOrName.find('\\') != std::string_view::npos) {
        return nullptr;
    }

    const auto& concepts = productionConceptCatalog();
    for (const auto& entry : concepts) {
        if (entry.code == codeOrName || entry.name == codeOrName) return &entry;
    }
    return nullptr;
}

std::string_view productionConceptStatusName(ProductionConceptStatus status) noexcept {
    switch (status) {
    case ProductionConceptStatus::Implemented: return "implemented";
    case ProductionConceptStatus::PartiallyCovered: return "partially_covered";
    case ProductionConceptStatus::CatalogOnly: return "catalog_only";
    }
    return "unknown";
}

bool validateProductionConceptCatalog(std::string* error) {
    const auto& concepts = productionConceptCatalog();
    if (concepts.size() != 133u) {
        if (error != nullptr) *error = "production concept catalogue must contain exactly 133 entries";
        return false;
    }

    for (std::size_t index = 0u; index < concepts.size(); ++index) {
        const auto& entry = concepts[index];
        const auto* code = entry.code.data();
        const auto codeLength = entry.code.size();
        if (ventu_production_id_validate(code, codeLength) != VENTU_PRODUCTION_ID_OK) {
            if (error != nullptr) *error = "invalid production concept ID: " + entry.code;
            return false;
        }
        if (entry.name.empty() || entry.family.empty()) {
            if (error != nullptr) *error = "production concept name/family must not be empty";
            return false;
        }
        if (entry.status != ProductionConceptStatus::CatalogOnly &&
            entry.implementationEvidence.empty()) {
            if (error != nullptr) *error = "implemented concept must carry source evidence: " + entry.code;
            return false;
        }

        const auto hash = ventu_production_id_hash(code, codeLength);
        for (std::size_t previous = 0u; previous < index; ++previous) {
            const auto& other = concepts[previous];
            if (entry.code == other.code) {
                if (error != nullptr) *error = "duplicate production concept code: " + entry.code;
                return false;
            }
            if (entry.name == other.name) {
                if (error != nullptr) *error = "duplicate production concept name: " + entry.name;
                return false;
            }
            if (hash == ventu_production_id_hash(other.code.data(), other.code.size())) {
                if (error != nullptr) *error = "production concept ID hash collision: " + entry.code;
                return false;
            }
        }
    }

    if (error != nullptr) error->clear();
    return true;
}

} // namespace ventu
