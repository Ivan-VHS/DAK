#pragma once

#include "generator.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu {

struct GenreContract {
    const char* id;
    int bpmMin;
    int bpmMax;
    double swingMin;
    double swingMax;
    double densityMin;
    double densityMax;
    double energyMin;
    double energyMax;
    double aggression;
    double brightness;
    double sampleAffinity;
    std::uint32_t requiredRoles;
    std::uint32_t optionalRoles;
};

struct GenreCompliance {
    bool compatible{false};
    double scorePercent{0.0};
    std::vector<std::string> violations;
};

const GenreContract& genreContractForStyle(Style style) noexcept;
GenreCompliance evaluateGenreContract(const Parameters& parameters);
std::string validateGenreContractStrict(const Parameters& parameters);
bool writeGenreContractReport(const Parameters& parameters,
                              const std::filesystem::path& outputDirectory,
                              std::string& error);

} // namespace ventu
