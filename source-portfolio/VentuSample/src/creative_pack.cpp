#include "creative_pack.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <system_error>
#include <utility>

namespace ventu {
namespace {

std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char character : value) {
        switch (character) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (character < 0x20u) out << ' ';
            else out << static_cast<char>(character);
        }
    }
    return out.str();
}

std::string packSlug(const std::string& name) {
    std::string slug;
    slug.reserve(name.size());
    for (const unsigned char character : name) {
        if (std::isalnum(character)) {
            slug.push_back(static_cast<char>(std::tolower(character)));
        } else if (character == '-' || character == '_' || character == ' ') {
            if (slug.empty() || slug.back() != '_') slug.push_back('_');
        }
    }
    while (!slug.empty() && slug.back() == '_') slug.pop_back();
    return slug.empty() ? "ventu_pack" : slug;
}

const char* domainName(CineForgeDomain domain) {
    switch (domain) {
    case CineForgeDomain::Game: return "game";
    case CineForgeDomain::OperatingSystem: return "operating_system";
    case CineForgeDomain::Application: return "application";
    }
    return "game";
}

const char* modeName(CreativePackMode mode) {
    switch (mode) {
    case CreativePackMode::Parameters: return "parameters";
    case CreativePackMode::Random: return "random";
    case CreativePackMode::Reference: return "reference";
    }
    return "parameters";
}

std::uint32_t makeSeed(std::uint32_t requested) {
    if (requested != 0u) return requested;
    std::random_device source;
    const std::uint32_t value =
        (static_cast<std::uint32_t>(source()) << 16u) ^
        static_cast<std::uint32_t>(source());
    return value == 0u ? 0x6d2b79f5u : value;
}

int randomValue(std::mt19937& random, int minimum, int maximum) {
    return std::uniform_int_distribution<int>(minimum, maximum)(random);
}

void randomizeParameters(Parameters& parameters, std::uint32_t seed) {
    std::mt19937 random(seed);
    parameters.style = static_cast<Style>(randomValue(random, 0, 13));
    parameters.bpm = randomValue(random, 68, 174);
    parameters.rootNote = randomValue(random, 0, 11);
    parameters.scale = static_cast<Scale>(randomValue(random, 0, 5));
    parameters.sampler = static_cast<Sampler>(randomValue(random, 0, 3));
    parameters.timbre = static_cast<Timbre>(randomValue(random, 0, 5));
    parameters.bars = randomValue(random, 2, 8);
    parameters.swingPercent = randomValue(random, 50, 66);
    parameters.densityPercent = randomValue(random, 35, 88);
    parameters.gritPercent = randomValue(random, 8, 54);
    parameters.saturationPercent = randomValue(random, 12, 58);
    parameters.stereoPercent = randomValue(random, 48, 88);
    parameters.snareOffsetMs = randomValue(random, -10, 18);
    parameters.microHumanize = true;
    parameters.tripletRolls = randomValue(random, 0, 1) != 0;
    parameters.vinylDust = randomValue(random, 0, 1) != 0;
    parameters.masteringEnabled = true;
}

bool makeDirectory(const std::filesystem::path& path, std::string& error) {
    std::error_code ec;
    if (!std::filesystem::create_directories(path, ec) && ec) {
        error = "Не удалось создать папку " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

bool writeAudio(const std::filesystem::path& path, const AudioBuffer& audio,
                std::vector<std::filesystem::path>& files, std::string& error) {
    if (!writeWave(path, audio, error)) return false;
    files.push_back(path);
    return true;
}

bool writeMidiAsset(const std::filesystem::path& path, const AudioBuffer& audio,
                    int bpm, std::vector<std::filesystem::path>& files,
                    std::string& error) {
    if (audio.midiNotes.empty()) return true;
    if (!writeMidi(path, audio, bpm, error)) return false;
    files.push_back(path);
    return true;
}

bool writeManifest(const CreativePackSettings& settings,
                   const Parameters& parameters,
                   const CreativePackResult& result,
                   const std::filesystem::path& path,
                   std::string& error) {
    std::ofstream manifest(path, std::ios::binary | std::ios::trunc);
    if (!manifest) {
        error = "Не удалось создать creative_pack.json.";
        return false;
    }

    manifest << "{\n"
             << "  \"schema\": \"ventu.creative-pack.v1\",\n"
             << "  \"generator\": \"VentuSample Creative Pack Foundry\",\n"
             << "  \"pack_name\": \"" << jsonEscape(settings.packName) << "\",\n"
             << "  \"asset_domain\": \"" << domainName(settings.domain) << "\",\n"
             << "  \"generation_mode\": \"" << modeName(settings.mode) << "\",\n"
             << "  \"seed\": " << result.seed << ",\n"
             << "  \"music\": {\n"
             << "    \"style\": \"" << jsonEscape(toString(parameters.style)) << "\",\n"
             << "    \"bpm\": " << parameters.bpm << ",\n"
             << "    \"key_root\": " << parameters.rootNote << ",\n"
             << "    \"scale\": \"" << jsonEscape(toString(parameters.scale)) << "\",\n"
             << "    \"bars\": " << parameters.bars << ",\n"
             << "    \"variations\": " << settings.musicVariations << ",\n"
             << "    \"sample_rate\": " << parameters.sampleRate << ",\n"
             << "    \"stems_included\": " << (settings.includeStems ? "true" : "false") << ",\n"
             << "    \"midi_included\": " << (settings.includeMidi ? "true" : "false") << "\n"
             << "  },\n";

    if (result.referenceAnalyzed) {
        manifest << "  \"reference_analysis\": {\n"
                 << "    \"source_file\": \"" << jsonEscape(settings.referencePath.filename().string()) << "\",\n"
                 << "    \"estimated_bpm\": " << result.reference.estimatedBpm << ",\n"
                 << "    \"tempo_confidence\": " << result.reference.tempoConfidence << ",\n"
                 << "    \"recommended_swing_percent\": " << result.reference.recommendedSwingPercent << ",\n"
                 << "    \"groove_confidence\": " << result.reference.grooveConfidence << ",\n"
                 << "    \"root_note\": " << result.reference.rootNote << ",\n"
                 << "    \"scale\": \"" << jsonEscape(toString(result.reference.scale)) << "\",\n"
                 << "    \"key_confidence\": " << result.reference.keyConfidence << ",\n"
                 << "    \"low_band_ratio\": " << result.reference.lowBandRatio << ",\n"
                 << "    \"mid_band_ratio\": " << result.reference.midBandRatio << ",\n"
                 << "    \"high_band_ratio\": " << result.reference.highBandRatio << ",\n"
                 << "    \"transients_per_second\": " << result.reference.transientsPerSecond << "\n"
                 << "  },\n";
    } else {
        manifest << "  \"reference_analysis\": null,\n";
    }

    manifest << "  \"files\": [\n";
    for (std::size_t index = 0; index < result.files.size(); ++index) {
        const auto relative = std::filesystem::relative(result.files[index], result.packDirectory);
        manifest << "    \"" << jsonEscape(relative.generic_string()) << "\""
                 << (index + 1u == result.files.size() ? "\n" : ",\n");
    }
    manifest << "  ]\n}\n";
    manifest.flush();
    if (!manifest.good()) {
        error = "Ошибка записи creative_pack.json.";
        return false;
    }
    return true;
}

} // namespace

bool generateCreativePack(const CreativePackSettings& settings,
                          CreativePackResult& result) {
    result = {};
    if (settings.outputDirectory.empty()) {
        result.error = "Выбери локальную папку экспорта.";
        return false;
    }
    if (settings.packName.empty() || settings.packName.size() > 120u) {
        result.error = "Название пака должно содержать от 1 до 120 байт.";
        return false;
    }
    if (settings.musicVariations < 1 || settings.musicVariations > 16) {
        result.error = "Количество музыкальных вариантов должно быть от 1 до 16.";
        return false;
    }
    if (settings.mode == CreativePackMode::Reference && settings.referencePath.empty()) {
        result.error = "Для режима «По референсу» выбери PCM16 WAV.";
        return false;
    }

    result.seed = makeSeed(settings.seed);
    Parameters parameters = settings.music;
    parameters.target = Target::FullLoop;
    parameters.variations = settings.musicVariations;
    parameters.seed = static_cast<int>(result.seed & 0x7fffffffu);
    parameters.exportMidi = settings.includeMidi;

    AudioBuffer referenceAudio;
    const AudioBuffer* referencePtr = nullptr;
    if (settings.mode == CreativePackMode::Random) {
        randomizeParameters(parameters, result.seed);
        parameters.exportMidi = settings.includeMidi;
    } else if (settings.mode == CreativePackMode::Reference) {
        std::string referenceError;
        referenceAudio = loadWave(settings.referencePath, referenceError);
        if (referenceAudio.samples.empty()) {
            result.error = referenceError;
            return false;
        }
        if (!analyzeReference(referenceAudio, result.reference, referenceError)) {
            result.error = referenceError;
            return false;
        }
        result.referenceAnalyzed = true;
        applyReference(result.reference, parameters, settings.referenceOptions);
        if (settings.referenceOptions.useReferenceAsChopSource) {
            parameters.sourceSamplePath = settings.referencePath.string();
            parameters.sourceMixPercent = std::clamp(
                settings.referenceOptions.referenceMixPercent, 0, 100);
            referencePtr = &referenceAudio;
        }
    }

    parameters.target = Target::FullLoop;
    parameters.variations = settings.musicVariations;
    parameters.seed = static_cast<int>(result.seed & 0x7fffffffu);
    parameters.exportMidi = settings.includeMidi;
    if (const auto issue = validate(parameters); !issue.empty()) {
        result.error = issue;
        return false;
    }

    const double musicDurationSeconds = 60.0 / static_cast<double>(parameters.bpm)
        * 4.0 * static_cast<double>(parameters.bars);
    const double musicOutputCount = settings.includeMusic
        ? static_cast<double>(settings.musicVariations) *
            (settings.includeStems ? 4.0 : 1.0)
        : 0.0;
    const double oneShotOutputCount = settings.includeOneShots
        ? static_cast<double>(settings.musicVariations) * 8.0
        : 0.0;
    const double musicBytes = musicDurationSeconds * parameters.sampleRate
        * 4.0 * musicOutputCount;
    const double oneShotBytes = 1.35 * parameters.sampleRate
        * 4.0 * oneShotOutputCount;
    const int cineForgeRate = parameters.sampleRate == 96000 ? 96000 : 48000;
    const double cineForgeEstimate = settings.includeCineForge
        ? 140.0 * 1024.0 * 1024.0 * static_cast<double>(cineForgeRate) / 96000.0
        : 0.0;
    if (musicBytes + oneShotBytes + cineForgeEstimate > 512.0 * 1024.0 * 1024.0) {
        result.error = "Расчётный объём полного creative pack превышает лимит 512 МиБ. "
            "Уменьши длину, число вариаций или отключи ненужные слои.";
        return false;
    }

    result.packDirectory = settings.outputDirectory /
        (packSlug(settings.packName) + "_seed_" + std::to_string(result.seed));
    std::error_code existsError;
    if (std::filesystem::exists(result.packDirectory, existsError) || existsError) {
        result.error = "Папка пака уже существует или её нельзя проверить. Существующие результаты не перезаписываются.";
        result.packDirectory.clear();
        return false;
    }
    if (!makeDirectory(result.packDirectory, result.error)) {
        result.packDirectory.clear();
        return false;
    }

    const auto musicDirectory = result.packDirectory / "Music";
    const auto stemsDirectory = result.packDirectory / "Stems";
    const auto oneShotsDirectory = result.packDirectory / "OneShots";
    const auto soundEffectsDirectory = result.packDirectory / "SoundFX";
    if (!makeDirectory(musicDirectory, result.error) ||
        !makeDirectory(stemsDirectory, result.error) ||
        !makeDirectory(oneShotsDirectory, result.error) ||
        !makeDirectory(soundEffectsDirectory, result.error)) return false;

    for (int variation = 0; variation < settings.musicVariations && settings.includeMusic; ++variation) {
        Parameters current = parameters;
        current.seed = static_cast<int>(deriveSeed(result.seed, variation, SeedDomain::Pattern)
            & 0x7fffffffu);
        const auto fullMix = render(current, variation, {}, referencePtr);
        if (fullMix.samples.empty()) {
            result.error = "Музыкальный движок вернул пустой full-mix.";
            return false;
        }

        std::ostringstream filename;
        filename << "Music_" << std::setw(2) << std::setfill('0') << (variation + 1) << ".wav";
        const auto mixPath = musicDirectory / filename.str();
        if (!writeAudio(mixPath, fullMix, result.files, result.error)) return false;

        if (settings.includeMidi) {
            auto midiPath = mixPath;
            midiPath.replace_extension(".mid");
            if (!writeMidiAsset(midiPath, fullMix, current.bpm,
                                result.files, result.error)) return false;
        }

        if (settings.includeStems) {
            const std::array<std::pair<Target, const char*>, 3> stemTargets{{
                {Target::Drums, "Drums"},
                {Target::Bass, "Bass"},
                {Target::Melody, "Melody"}
            }};
            for (const auto& [target, stemName] : stemTargets) {
                Parameters stemParameters = current;
                stemParameters.target = target;
                stemParameters.exportMidi = false;
                AudioBuffer stem;
                if (target == Target::Melody) {
                    stem = render(stemParameters, variation, {}, referencePtr);
                } else {
                    stemParameters.sourceMixPercent = 0;
                    stem = render(stemParameters, variation);
                }
                if (stem.samples.empty()) {
                    result.error = std::string("Не удалось создать stem: ") + stemName;
                    return false;
                }
                std::ostringstream stemFilename;
                stemFilename << stemName << "_" << std::setw(2) << std::setfill('0')
                             << (variation + 1) << ".wav";
                if (!writeAudio(stemsDirectory / stemFilename.str(), stem,
                                result.files, result.error)) return false;
            }
        }
    }

    if (settings.includeOneShots) {
        Parameters kitParameters = parameters;
        kitParameters.target = Target::OneShotKit;
        kitParameters.exportMidi = false;
        const std::array<const char*, 8> hitNames{
            "kick", "snare", "hat", "clap", "rim", "perc", "bass", "pluck"
        };
        for (int variation = 0; variation < settings.musicVariations; ++variation) {
            for (const char* hit : hitNames) {
                const auto audio = render(kitParameters, variation, hit);
                if (audio.samples.empty()) {
                    result.error = std::string("Не удалось создать one-shot: ") + hit;
                    return false;
                }
                std::ostringstream filename;
                filename << hit << "_" << std::setw(2) << std::setfill('0')
                         << (variation + 1) << ".wav";
                if (!writeAudio(oneShotsDirectory / filename.str(), audio,
                                result.files, result.error)) return false;
            }
        }
    }

    if (settings.includeCineForge) {
        CineForgeSettings effects;
        effects.scenePrompt = settings.packName + " / " + domainName(settings.domain)
            + " / procedural sound design";
        effects.bpm = parameters.bpm;
        effects.rootNote = parameters.rootNote;
        effects.bars = parameters.bars;
        effects.packSize = 12;
        effects.seed = result.seed;
        effects.sampleRate = parameters.sampleRate == 22050 || parameters.sampleRate == 44100
            ? 48000 : parameters.sampleRate;
        effects.encoding = CineForgeEncoding::Pcm24;
        effects.domain = settings.domain;
        effects.outputDirectory = soundEffectsDirectory;

        CineForgeResult soundResult;
        if (!generateCineForgePack(effects, soundResult)) {
            result.error = soundResult.error;
            return false;
        }
        result.previewPath = soundResult.previewPath;
        result.files.push_back(soundResult.manifestPath);
        result.files.push_back(soundResult.previewPath);
        for (const auto& asset : soundResult.assets)
            result.files.insert(result.files.end(), asset.files.begin(), asset.files.end());
    }

    result.manifestPath = result.packDirectory / "creative_pack.json";
    if (!writeManifest(settings, parameters, result, result.manifestPath, result.error))
        return false;
    result.files.push_back(result.manifestPath);
    result.success = true;
    return true;
}

} // namespace ventu
