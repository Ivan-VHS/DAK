#include "genre_contract.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <cstdio>
#include <string>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void style_contracts_are_distinct()
{
    const auto& boomBap = ventu::genreContractForStyle(ventu::Style::BoomBap);
    const auto& gUnit = ventu::genreContractForStyle(ventu::Style::GUnit);
    const auto& ukDrill = ventu::genreContractForStyle(ventu::Style::UKDrill);
    require(std::string(boomBap.id) == "boom_bap", "Boom Bap profile id should be stable");
    require(std::string(gUnit.id) == "g_unit", "G-Unit profile id should be stable");
    require(gUnit.bpmMax < ukDrill.bpmMin, "G-Unit and UK Drill should retain distinct tempo envelopes");
}

void compliance_and_strict_mode()
{
    ventu::Parameters parameters;
    parameters.style = ventu::Style::GUnit;
    parameters.bpm = 93;
    parameters.swingPercent = 58;
    parameters.densityPercent = 64;
    auto compliance = ventu::evaluateGenreContract(parameters);
    require(compliance.compatible, "93 BPM G-Unit settings should satisfy the base profile");
    require(compliance.scorePercent > 50.0 && compliance.scorePercent <= 100.0,
            "profile similarity score should be bounded");

    parameters.bpm = 170;
    compliance = ventu::evaluateGenreContract(parameters);
    require(!compliance.compatible, "tempo outside the genre envelope should be reported");
    parameters.strictGenreContract = true;
    require(!ventu::validate(parameters).empty(),
            "strict genre mode should reject parameters outside the genre envelope");
    parameters.strictGenreContract = false;
    require(ventu::validate(parameters).empty(),
            "advisory genre mode should preserve the ordinary render parameter policy");
}

void report_is_versioned_and_deterministic()
{
    const auto output = std::filesystem::temp_directory_path() / "ventusample-genre-contract-test";
    std::error_code ec;
    std::filesystem::remove_all(output, ec);
    std::filesystem::create_directories(output, ec);
    require(!ec, "report test directory should be created");

    ventu::Parameters parameters;
    parameters.style = ventu::Style::GUnit;
    parameters.bpm = 93;
    parameters.swingPercent = 58;
    std::string error;
    require(ventu::writeGenreContractReport(parameters, output, error),
            "genre report should be written");
    std::ifstream stream(output / "ventusample_genre_report.v1.json", std::ios::binary);
    const std::string first((std::istreambuf_iterator<char>(stream)),
                            std::istreambuf_iterator<char>());
    require(first.find("reaper.music.genre-profile.v1") != std::string::npos,
            "report should identify the shared Reaper genre-profile contract");
    require(first.find("\"profile_id\": \"g_unit\"") != std::string::npos,
            "report should identify the chosen genre");
    require(first.find("\"seed\": 2500") != std::string::npos,
            "report should preserve the generation seed");
    require(!ventu::writeGenreContractReport(parameters, output, error),
            "report writer must not overwrite an existing report");
    std::filesystem::remove_all(output, ec);
}

} // namespace

int main()
{
    try {
        style_contracts_are_distinct();
            compliance_and_strict_mode();
            report_is_versioned_and_deterministic();
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "genre contract test failed: %s\\n", error.what());
        return 1;
    }
}
