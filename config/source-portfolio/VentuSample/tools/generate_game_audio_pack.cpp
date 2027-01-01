#include "game_audio_pack.hpp"

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 5) {
        std::cerr << "Usage: ventusample_game_audio_pack <output-directory> [project-name] [seed] [bars-per-section]\n";
        return 2;
    }

    ventu::game_audio::PackSettings settings;
    settings.output_directory = std::filesystem::path(argv[1]);
    if (argc >= 3) settings.project_name = argv[2];
    if (argc >= 4) {
        std::uint32_t seed = 0;
        const std::string_view value(argv[3]);
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), seed);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) {
            std::cerr << "Seed must be an unsigned 32-bit integer.\n";
            return 2;
        }
        settings.seed = seed;
    }
    if (argc >= 5) {
        int bars = 0;
        const std::string_view value(argv[4]);
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), bars);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) {
            std::cerr << "Bars per section must be an integer.\n";
            return 2;
        }
        settings.bars_per_section = bars;
    }

    const auto result = ventu::game_audio::generate(settings);
    if (!result.success) {
        std::cerr << "Game audio pack generation failed: " << result.error << '\n';
        return 1;
    }

    std::cout << "Generated " << result.assets.size() << " audio assets.\n"
              << "Pack: " << result.pack_directory.string() << '\n'
              << "Manifest: " << result.manifest_path.string() << '\n';
    for (const auto& asset : result.assets)
        std::cout << "  " << asset.category << '/' << asset.file << " ("
                  << asset.duration_seconds << " s)\n";
    return 0;
}
