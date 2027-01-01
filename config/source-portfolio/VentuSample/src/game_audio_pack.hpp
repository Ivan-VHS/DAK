#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu::game_audio {

struct PackSettings {
    std::filesystem::path output_directory;
    std::string project_name{"VentuSample AAA Starter Pack"};
    std::uint32_t seed{20261219u};
    int sample_rate{48000};
    int bpm{96};
    int bars_per_section{6};
};

struct AssetInfo {
    std::string category;
    std::string file;
    double duration_seconds{0.0};
    double peak{0.0};
    double rms{0.0};
    bool loopable{false};
};

struct PackResult {
    bool success{false};
    std::string error;
    std::filesystem::path pack_directory;
    std::filesystem::path manifest_path;
    std::vector<AssetInfo> assets;
};

std::string validate(const PackSettings& settings);
PackResult generate(const PackSettings& settings);

} // namespace ventu::game_audio
