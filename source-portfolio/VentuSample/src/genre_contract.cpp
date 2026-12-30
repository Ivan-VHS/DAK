#include "genre_contract.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <system_error>

namespace ventu {
namespace {

constexpr std::uint32_t kick = 1u << 0;
constexpr std::uint32_t snare = 1u << 1;
constexpr std::uint32_t hat = 1u << 2;
constexpr std::uint32_t bass = 1u << 3;
constexpr std::uint32_t sample = 1u << 4;
constexpr std::uint32_t pad = 1u << 5;
constexpr std::uint32_t lead = 1u << 6;
constexpr std::uint32_t fx = 1u << 7;
constexpr std::uint32_t commonDrums = kick | snare;
constexpr std::uint32_t optionalLayers = hat | bass | sample | pad | lead | fx;

constexpr std::array<GenreContract, 14> contracts{{
    {"boom_bap", 78, 105, 0.54, 0.64, 0.30, 0.78, 0.35, 0.85, 0.45, 0.35, 0.95, commonDrums, optionalLayers},
    {"east_coast", 82, 110, 0.53, 0.63, 0.30, 0.80, 0.40, 0.85, 0.55, 0.45, 0.90, commonDrums, optionalLayers},
    {"harlem_dip_trap", 82, 112, 0.54, 0.66, 0.35, 0.90, 0.45, 0.95, 0.72, 0.50, 0.85, commonDrums, optionalLayers},
    {"g_unit", 80, 110, 0.55, 0.62, 0.35, 0.78, 0.45, 0.90, 0.68, 0.35, 0.92, commonDrums, optionalLayers},
    {"modern_trap", 110, 175, 0.50, 0.58, 0.40, 0.95, 0.40, 0.95, 0.72, 0.65, 0.20, commonDrums, optionalLayers},
    {"atlanta_trap", 115, 170, 0.50, 0.59, 0.40, 0.95, 0.45, 0.95, 0.78, 0.60, 0.20, commonDrums, optionalLayers},
    {"uk_drill", 125, 150, 0.50, 0.57, 0.40, 0.90, 0.55, 0.95, 0.85, 0.60, 0.15, commonDrums, optionalLayers},
    {"uk_grime", 130, 150, 0.50, 0.58, 0.45, 0.95, 0.55, 0.95, 0.82, 0.70, 0.15, commonDrums, optionalLayers},
    {"memphis", 65, 110, 0.50, 0.58, 0.40, 0.90, 0.55, 0.95, 0.90, 0.35, 0.25, commonDrums, optionalLayers},
    {"jazz_rap", 75, 115, 0.53, 0.63, 0.25, 0.70, 0.30, 0.80, 0.30, 0.55, 0.70, commonDrums, optionalLayers},
    {"g_funk", 80, 115, 0.52, 0.62, 0.30, 0.78, 0.40, 0.85, 0.35, 0.55, 0.75, commonDrums, optionalLayers},
    {"boom_trap", 88, 135, 0.53, 0.64, 0.40, 0.90, 0.50, 0.95, 0.75, 0.50, 0.65, commonDrums, optionalLayers},
    {"cripple_trill", 80, 150, 0.55, 0.68, 0.40, 0.95, 0.60, 0.98, 0.85, 0.45, 0.75, commonDrums, optionalLayers},
    {"billionaire_golden_era", 80, 105, 0.54, 0.62, 0.40, 0.80, 0.50, 0.90, 0.55, 0.35, 0.98, commonDrums | sample, optionalLayers & ~sample}
}};

double clamp01(double value) noexcept
{
    return std::clamp(value, 0.0, 1.0);
}

double rangeFit(double value, double minimum, double maximum, double tolerance) noexcept
{
    if (value >= minimum && value <= maximum) return 1.0;
    const double distance = value < minimum ? minimum - value : value - maximum;
    return clamp01(1.0 - distance / tolerance);
}

double pointFit(double value, double target, double tolerance) noexcept
{
    return clamp01(1.0 - std::abs(value - target) / tolerance);
}

std::string jsonEscape(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (const char character : value) {
        switch (character) {
        case '"': escaped += "\\\""; break;
        case '\\': escaped += "\\\\"; break;
        case '\n': escaped += "\\n"; break;
        case '\r': escaped += "\\r"; break;
        case '\t': escaped += "\\t"; break;
        default:
            if (static_cast<unsigned char>(character) >= 0x20u) escaped += character;
            break;
        }
    }
    return escaped;
}

} // namespace

const GenreContract& genreContractForStyle(Style style) noexcept
{
    const auto index = static_cast<std::size_t>(style);
    return contracts[index < contracts.size() ? index : 1u];
}

GenreCompliance evaluateGenreContract(const Parameters& parameters)
{
    const auto& contract = genreContractForStyle(parameters.style);
    GenreCompliance result;
    const double swing = static_cast<double>(parameters.swingPercent) / 100.0;
    const double density = static_cast<double>(parameters.densityPercent) / 100.0;
    const double grit = clamp01(static_cast<double>(parameters.gritPercent) / 100.0);
    const double saturation = clamp01(static_cast<double>(parameters.saturationPercent) / 100.0);
    const double aggression = 0.5 * (grit + saturation);
    const double brightness = clamp01(static_cast<double>(parameters.lowPassHz) / 20000.0);
    const double sampleAffinity = static_cast<double>(parameters.sourceMixPercent) / 100.0;
    const double energy = clamp01(0.60 * density + 0.20 * saturation + 0.20 * grit);

    const double bpmFit = rangeFit(static_cast<double>(parameters.bpm),
                                   contract.bpmMin, contract.bpmMax, 24.0);
    const double swingFit = rangeFit(swing, contract.swingMin, contract.swingMax, 0.12);
    const double densityFit = rangeFit(density, contract.densityMin, contract.densityMax, 0.20);
    const double energyFit = rangeFit(energy, contract.energyMin, contract.energyMax, 0.20);
    const double aggressionFit = pointFit(aggression, contract.aggression, 0.55);
    const double brightnessFit = pointFit(brightness, contract.brightness, 0.65);
    const double sampleFit = pointFit(sampleAffinity, contract.sampleAffinity, 0.70);

    if (parameters.bpm < contract.bpmMin || parameters.bpm > contract.bpmMax)
        result.violations.emplace_back("BPM is outside the genre contract");
    if (swing < contract.swingMin || swing > contract.swingMax)
        result.violations.emplace_back("swing is outside the genre contract");
    if (density < contract.densityMin || density > contract.densityMax)
        result.violations.emplace_back("density is outside the genre contract");
    if (energy < contract.energyMin || energy > contract.energyMax)
        result.violations.emplace_back("derived energy is outside the genre contract");

    result.compatible = result.violations.empty();
    result.scorePercent = 100.0 * (bpmFit + swingFit + densityFit + energyFit +
                                    aggressionFit + brightnessFit + sampleFit) / 7.0;
    return result;
}

std::string validateGenreContractStrict(const Parameters& parameters)
{
    const auto report = evaluateGenreContract(parameters);
    if (report.compatible) return {};
    std::ostringstream message;
    message << "Genre contract '" << genreContractForStyle(parameters.style).id
            << "' rejected the render: " << report.violations.front() << '.';
    return message.str();
}

bool writeGenreContractReport(const Parameters& parameters,
                              const std::filesystem::path& outputDirectory,
                              std::string& error)
{
    const auto& contract = genreContractForStyle(parameters.style);
    const auto compliance = evaluateGenreContract(parameters);
    const auto finalPath = outputDirectory / "ventusample_genre_report.v1.json";
    const auto temporaryPath = outputDirectory / "ventusample_genre_report.v1.json.tmp";
    std::error_code filesystemError;
    if (std::filesystem::exists(finalPath, filesystemError) || filesystemError) {
        error = "Жанровый отчёт уже существует или недоступен для проверки.";
        return false;
    }

    std::ofstream stream(temporaryPath, std::ios::binary | std::ios::trunc);
    if (!stream) {
        error = "Не удалось создать жанровый отчёт.";
        return false;
    }

    stream << std::fixed << std::setprecision(6);
    stream << "{\n"
           << "  \"schema\": \"ventusample.genre-report.v1\",\n"
           << "  \"profile_schema\": \"reaper.music.genre-profile.v1\",\n"
           << "  \"profile\": {\n"
           << "    \"profile_id\": \"" << jsonEscape(contract.id) << "\",\n"
           << "    \"bpm_min\": " << contract.bpmMin << ",\n"
           << "    \"bpm_max\": " << contract.bpmMax << ",\n"
           << "    \"meter_numerator\": 4,\n"
           << "    \"meter_denominator\": 4,\n"
           << "    \"swing_min\": " << contract.swingMin << ",\n"
           << "    \"swing_max\": " << contract.swingMax << ",\n"
           << "    \"density_min\": " << contract.densityMin << ",\n"
           << "    \"density_max\": " << contract.densityMax << ",\n"
           << "    \"energy_min\": " << contract.energyMin << ",\n"
           << "    \"energy_max\": " << contract.energyMax << ",\n"
           << "    \"aggression\": " << contract.aggression << ",\n"
           << "    \"brightness\": " << contract.brightness << ",\n"
           << "    \"sample_affinity\": " << contract.sampleAffinity << ",\n"
           << "    \"required_roles\": " << contract.requiredRoles << ",\n"
           << "    \"optional_roles\": " << contract.optionalRoles << ",\n"
           << "    \"seed\": " << (parameters.seed < 0 ? 0 : parameters.seed) << "\n"
           << "  },\n"
           << "  \"render\": {\n"
           << "    \"style\": \"" << jsonEscape(toString(parameters.style)) << "\",\n"
           << "    \"bpm\": " << parameters.bpm << ",\n"
           << "    \"swing_percent\": " << parameters.swingPercent << ",\n"
           << "    \"density_percent\": " << parameters.densityPercent << ",\n"
           << "    \"grit_percent\": " << parameters.gritPercent << ",\n"
           << "    \"saturation_percent\": " << parameters.saturationPercent << ",\n"
           << "    \"source_mix_percent\": " << parameters.sourceMixPercent << ",\n"
           << "    \"seed\": " << parameters.seed << "\n"
           << "  },\n"
           << "  \"compliance\": {\n"
           << "    \"compatible\": " << (compliance.compatible ? "true" : "false") << ",\n"
           << "    \"score_percent\": " << compliance.scorePercent << ",\n"
           << "    \"strict_mode\": " << (parameters.strictGenreContract ? "true" : "false") << ",\n"
           << "    \"violations\": [";
    for (std::size_t index = 0; index < compliance.violations.size(); ++index) {
        if (index != 0u) stream << ", ";
        stream << "\"" << jsonEscape(compliance.violations[index]) << "\"";
    }
    stream << "]\n  }\n}\n";
    stream.flush();
    if (!stream.good()) {
        stream.close();
        std::filesystem::remove(temporaryPath, filesystemError);
        error = "Ошибка записи жанрового отчёта.";
        return false;
    }
    stream.close();

    std::filesystem::rename(temporaryPath, finalPath, filesystemError);
    if (filesystemError) {
        std::filesystem::remove(temporaryPath, filesystemError);
        error = "Не удалось атомарно опубликовать жанровый отчёт.";
        return false;
    }
    error.clear();
    return true;
}

} // namespace ventu
