#include "game_audio_pack.hpp"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::vector<unsigned char> readBytes(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::uint32_t read32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1u]) << 8u) |
        (static_cast<std::uint32_t>(bytes[offset + 2u]) << 16u) |
        (static_cast<std::uint32_t>(bytes[offset + 3u]) << 24u);
}

void verifyWave(const std::filesystem::path& path, int sample_rate) {
    const auto bytes = readBytes(path);
    require(bytes.size() > 44u, "WAV must contain a header and PCM frames");
    require(std::string(bytes.begin(), bytes.begin() + 4) == "RIFF", "WAV must have RIFF signature");
    require(std::string(bytes.begin() + 8, bytes.begin() + 12) == "WAVE", "WAV must have WAVE form");
    require(read32(bytes, 24u) == static_cast<std::uint32_t>(sample_rate), "WAV sample rate must match");
    require(bytes[22] == 2u && bytes[23] == 0u, "WAV must be stereo");
    require(bytes[34] == 24u && bytes[35] == 0u, "WAV must be signed PCM24");
    require(read32(bytes, 40u) + 44u == bytes.size(), "WAV data length must match file size");
}
}

int main() {
    const auto root = std::filesystem::temp_directory_path() / "ventu-game-audio-pack-tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root / "first", ec);
    require(!ec, "test output directory must be created");

    ventu::game_audio::PackSettings settings;
    settings.output_directory = root / "first";
    settings.project_name = "Parity Test Pack";
    settings.seed = 123456u;
    settings.sample_rate = 48000;
    settings.bpm = 120;
    settings.bars_per_section = 1;
    const auto first = ventu::game_audio::generate(settings);
    require(first.success, "first deterministic pack must generate");
    require(first.assets.size() == 22u, "pack must contain one full master, five stems and sixteen effects");
    require(std::filesystem::is_regular_file(first.manifest_path), "manifest must be published");
    require(std::filesystem::is_regular_file(first.pack_directory / "PACK_README.txt"),
            "pack readme must be published");
    verifyWave(first.pack_directory / "music/main_theme_full.wav", settings.sample_rate);
    verifyWave(first.pack_directory / "music/stems/strings.wav", settings.sample_rate);
    verifyWave(first.pack_directory / "game/combat/blade_impact.wav", settings.sample_rate);
    verifyWave(first.pack_directory / "duck-os/startup.wav", settings.sample_rate);

    std::ifstream manifest_file(first.manifest_path, std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(manifest_file)), std::istreambuf_iterator<char>());
    require(manifest.find("ventusample.game-audio-pack.v1") != std::string::npos, "manifest schema must be versioned");
    require(manifest.find("original procedural synthesis") != std::string::npos, "manifest must state asset provenance");
    require(manifest.find("dark_engine_room_loop.wav") != std::string::npos, "manifest must include the loopable environment bed");
    require(manifest.find("\"loopable\": true") != std::string::npos, "manifest must preserve loop metadata");

    std::filesystem::create_directories(root / "second", ec);
    require(!ec, "second output directory must be created");
    settings.output_directory = root / "second";
    const auto second = ventu::game_audio::generate(settings);
    require(second.success, "second deterministic pack must generate");
    require(readBytes(first.pack_directory / "music/main_theme_full.wav") ==
            readBytes(second.pack_directory / "music/main_theme_full.wav"),
            "fixed seed must produce byte-identical music master");
    require(readBytes(first.pack_directory / "duck-os/notification.wav") ==
            readBytes(second.pack_directory / "duck-os/notification.wav"),
            "fixed seed must produce byte-identical OS sounds");

    const auto duplicate = ventu::game_audio::generate(settings);
    require(!duplicate.success, "existing pack must never be overwritten");
    require(ventu::game_audio::validate(settings).empty(), "valid settings must remain accepted");
    auto invalid = settings;
    invalid.bpm = 20;
    require(!ventu::game_audio::validate(invalid).empty(), "invalid BPM must be rejected");
    invalid = settings;
    invalid.bars_per_section = 7;
    require(!ventu::game_audio::validate(invalid).empty(), "oversized render request must be rejected");

    std::filesystem::remove_all(root, ec);
    std::cout << "VentuSample game audio pack tests passed.\n";
    return 0;
}
